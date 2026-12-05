#!/usr/bin/env python3
"""Run the PSS-480 firmware on a 65C02 emulator (py65) and log what it writes
to the OPU's FM registers.

Usage (from a venv with py65 installed):
    python -I fwemu.py <xe418c0-077.ic4> [script.json]

The hardware model is deliberately minimal and only as good as needed to get
the firmware to play notes from MIDI:

  $0000-$01FF  internal RAM (zero page + stack)
  $0200        FM status read: bit 7 busy (always 0), bits 0-3 timer flags
  $0201-$02FF  FM register writes (logged); 0A/0B load a timer, 0C-0F ack it
  $0300-$03FF  peripherals: $0320 MIDI data, $0321 MIDI status
               (bit 7 RX full, bit 5 TX empty), $0327 MIDI control, $0328 TX
  $1800        ROM bank for the $4000-$7FFF window
  $1801-$18FF  gate array (keys, buttons, LEDs): reads return KEY_IDLE
  $2000-$3FFF  external RAM
  $4000-$7FFF  banked ROM, $8000-$FFFF fixed ROM (file 0x0000-0x7FFF)

Timers count in FM sample periods (5.5 MHz / 96), which is what the tempo
table suggests (docs/opu-model.md). The CPU clock is assumed to be 5.5 MHz / 4,
so one sample is 24 CPU cycles.
"""
import json
import sys

from py65.devices.mpu65c02 import MPU

CYCLES_PER_SAMPLE = 24
SAMPLE_RATE = 5_500_000 / 96
KEY_IDLE = 0xFF


class Hardware:
    def __init__(self, rom):
        self.rom = rom
        self.ram = bytearray(0x10000)
        self.bank = 2
        self.fm_regs = bytearray(256)
        self.fm_log = []            # (sample, reg, value)
        self.timer_value = [0] * 4
        self.timer_count = [0] * 4
        self.timer_on = [False] * 4
        self.timer_flags = 0
        self.timer_index = 0
        self.midi_in = []           # pending bytes
        self.rx_full = False
        self.rx_byte = 0
        self.midi_ctrl = 0
        self.midi_out = []
        self.sample = 0
        self.unknown = {}
        self.inputs = {}            # address -> value for key/button reads
        self.select = {0x1801: 0, 0x1802: 0, 0x319: 0xFF, 0x31A: 0xFF}
        self.pressed = set()        # (select register, select value, bit) held down

    # memory interface used by py65 -------------------------------------
    def __getitem__(self, a):
        if a >= 0x8000:
            return self.rom[a - 0x8000]
        if a >= 0x4000:
            return self.rom[self.bank * 0x4000 + (a - 0x4000)]
        if a >= 0x2000 or a < 0x200:
            return self.ram[a]
        if a == 0x200:
            return self.timer_flags & 0x0F
        if a == 0x320:
            self.rx_full = False
            return self.rx_byte
        if a == 0x321:
            return (0x80 if self.rx_full else 0) | 0x20
        if a == 0x318:
            v = KEY_IDLE
            for reg, sel, bit in self.pressed:
                if self.select.get(reg) == sel:
                    v &= ~(1 << bit)
            return v
        if 0x1800 <= a < 0x1900:
            self.unknown[('r', a)] = self.unknown.get(('r', a), 0) + 1
            return self.inputs.get(a, KEY_IDLE)
        self.unknown[('r', a)] = self.unknown.get(('r', a), 0) + 1
        return self.ram[a]

    def __setitem__(self, a, v):
        v &= 0xFF
        if a >= 0x4000:
            return  # ROM
        if a >= 0x2000 or a < 0x200:
            self.ram[a] = v
            return
        if 0x200 < a < 0x300:
            self.fm_write(a - 0x200, v)
            return
        if a == 0x1800:
            self.bank = v & 0x0F
            return
        if a == 0x327:
            self.midi_ctrl = v
            return
        if a in self.select:
            self.select[a] = v
        if a == 0x328:
            self.midi_out.append(v)
            return
        self.unknown[('w', a)] = self.unknown.get(('w', a), 0) + 1
        self.ram[a] = v

    # FM chip ------------------------------------------------------------
    def fm_write(self, reg, v):
        self.fm_regs[reg] = v
        if reg == 0x0A:
            self.timer_index = v >> 6
            self.timer_hi = v & 0x3F
        elif reg == 0x0B:
            n = self.timer_index
            self.timer_value[n] = (self.timer_hi << 8) | v
        elif 0x0C <= reg <= 0x0F:
            n = reg - 0x0C
            self.timer_flags &= ~(1 << n)
            if not self.timer_on[n] or self.timer_count[n] <= 0:
                self.timer_count[n] = self.timer_value[n]
            self.timer_on[n] = (v & 1) != 0 or v != 0
        else:
            self.fm_log.append((self.sample, reg, v))

    def tick_sample(self):
        self.sample += 1
        for n in range(4):
            if self.timer_on[n] and self.timer_value[n] > 0:
                self.timer_count[n] -= 1
                if self.timer_count[n] <= 0:
                    self.timer_count[n] += self.timer_value[n]
                    self.timer_flags |= 1 << n
        # MIDI: 31250 baud = one byte per 320 us, about 18 samples
        if not self.rx_full and self.midi_in and self.sample % 18 == 0:
            self.rx_byte = self.midi_in.pop(0)
            self.rx_full = True

    def irq_pending(self):
        return self.timer_flags != 0 or self.rx_full


class Emulator:
    def __init__(self, rom_path):
        rom = open(rom_path, "rb").read()
        self.hw = Hardware(rom)
        self.cpu = MPU(memory=self.hw)
        self.cpu.reset()
        self.cpu.pc = self.cpu.WordAt(0xFFFC)
        self.cycle_acc = 0

    def run_samples(self, n):
        cpu, hw = self.cpu, self.hw
        target = hw.sample + n
        while hw.sample < target:
            before = cpu.processorCycles
            cpu.step()
            self.cycle_acc += cpu.processorCycles - before
            while self.cycle_acc >= CYCLES_PER_SAMPLE:
                self.cycle_acc -= CYCLES_PER_SAMPLE
                hw.tick_sample()
            if hw.irq_pending() and not (cpu.p & cpu.INTERRUPT):
                cpu.irq()

    def run_steps(self, steps):
        cpu, hw = self.cpu, self.hw
        for _ in range(steps):
            before = cpu.processorCycles
            cpu.step()
            self.cycle_acc += cpu.processorCycles - before
            while self.cycle_acc >= CYCLES_PER_SAMPLE:
                self.cycle_acc -= CYCLES_PER_SAMPLE
                hw.tick_sample()
            if hw.irq_pending() and not (cpu.p & cpu.INTERRUPT):
                cpu.irq()

    def run_seconds(self, s):
        self.run_samples(int(s * SAMPLE_RATE))

    def midi(self, *data):
        self.hw.midi_in.extend(data)


def main():
    emu = Emulator(sys.argv[1])
    emu.run_seconds(1.0)
    hw = emu.hw
    print(f"after boot: {len(hw.fm_log)} FM writes, pc=${emu.cpu.pc:04X}")
    print("timers:", [hex(v) for v in hw.timer_value], "on", hw.timer_on)
    top = sorted(hw.unknown.items(), key=lambda kv: -kv[1])[:20]
    print("other I/O:", [(k[0], hex(k[1]), c) for k, c in top])


if __name__ == "__main__":
    main()


def call(emu, addr, zp=None, max_samples=20000):
    """Call a firmware subroutine as if with JSR, with optional zero-page
    arguments ({0x03: 1, ...}). Returns when it executes RTS to the sentinel."""
    cpu, hw = emu.cpu, emu.hw
    sentinel = 0x3FF0
    hw.ram[sentinel] = 0xDB  # STP: never executed, we stop before it
    for k, v in (zp or {}).items():
        hw.ram[k] = v
    ret = sentinel - 1
    cpu.stPush((ret >> 8) & 0xFF)
    cpu.stPush(ret & 0xFF)
    saved_pc = cpu.pc
    cpu.pc = addr
    start = hw.sample
    while cpu.pc != sentinel and hw.sample - start < max_samples:
        emu.run_steps(1)
    ok = cpu.pc == sentinel
    cpu.pc = saved_pc
    return ok
