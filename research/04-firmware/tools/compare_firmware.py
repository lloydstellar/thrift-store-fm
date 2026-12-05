#!/usr/bin/env python3
"""Compare our firmware layer (pss480-regtrace) with the original firmware
running in fwemu, register by register.

Usage: python -I compare_firmware.py <rom> <path/to/pss480-regtrace> [voices...]

For each voice the same MIDI script runs through both, in mode 99. Then the
registers of every channel that played a note are compared.
"""
import copy
import subprocess
import sys

sys.path.insert(0, __file__.rsplit('/', 1)[0])
import fwemu  # noqa: E402

OP_BASES = (0x40, 0x60, 0x80, 0xA0, 0xC0, 0xE0)
CH_BASES = (0x18, 0x20, 0x28, 0x30, 0x38)


def script_for(voice):
    return [
        f"pc {voice}", "wait 100",
        "on 60 100", "wait 600",
        "on 72 40", "wait 300",
        "off 60", "wait 50",
        "cc 64 127", "wait 50",
        "on 41 127", "wait 50",
        "off 72", "wait 50",
        "bend 96", "wait 50",
        "cc 1 0", "wait 50",
    ]


def run_emu(base, lines):
    e = copy.deepcopy(base)
    n0 = len(e.hw.fm_log)
    for line in lines:
        p = line.split()
        cmd, a = p[0], int(p[1]) if len(p) > 1 else 0
        b = int(p[2]) if len(p) > 2 else 0
        if cmd == "pc":
            e.midi(0xC0, a)
        elif cmd == "on":
            e.midi(0x90, a, b)
        elif cmd == "off":
            e.midi(0x80, a, 0)
        elif cmd == "bend":
            e.midi(0xE0, 0, a)
        elif cmd == "cc":
            e.midi(0xB0, a, b)
        elif cmd == "wait":
            e.run_seconds(a / 1000)
    regs, keyed = {}, set()
    for s, r, v in e.hw.fm_log:
        regs[(r, v >> 7) if 0x18 <= r < 0x40 else (r, 0)] = (v & 0x7F) if 0x18 <= r < 0x40 else v
    for s, r, v in e.hw.fm_log[n0:]:
        if r == 0x08:
            pair = v & 7
            if v & 0x18:
                keyed.add(pair * 2)
            if v & 0x60:
                keyed.add(pair * 2 + 1)
    return regs, keyed


def run_ours(tool, lines):
    out = subprocess.run([tool], input="\n".join(lines) + "\n", capture_output=True, text=True, check=True).stdout
    regs = {}
    for line in out.split("\n"):
        if line:
            r, s, v = line.split()
            regs[(int(r, 16), int(s))] = int(v, 16)
    return regs


def channel_keys(ch):
    slot = (ch >> 1) | ((ch & 1) << 4)
    keys = [(base + slot + 8 * car, 0) for base in OP_BASES for car in (0, 1)]
    keys += [(base + (ch >> 1), ch & 1) for base in CH_BASES]
    return keys


def main():
    rom, tool = sys.argv[1], sys.argv[2]
    voices = [int(v) for v in sys.argv[3:]] or list(range(100))
    base = fwemu.Emulator(rom)
    base.run_seconds(1.5)
    fwemu.call(base, 0xE815, {0x03: 1})  # MIDI mode 99
    base.run_seconds(0.3)

    total_diff = 0
    for v in voices:
        lines = script_for(v)
        emu, keyed = run_emu(base, lines)
        ours = run_ours(tool, lines)
        diffs = []
        for ch in sorted(keyed):
            for k in channel_keys(ch):
                if emu.get(k) != ours.get(k):
                    diffs.append(f"ch{ch} {k[0]:02x}/{k[1]}: fw={emu.get(k, -1):02x} ours={ours.get(k, -1):02x}")
        total_diff += len(diffs)
        print(f"voice {v:2d}: channels {sorted(keyed)} {'OK' if not diffs else str(len(diffs)) + ' diffs'}")
        for d in diffs[:12]:
            print("   ", d)
    print("total differences:", total_diff)


if __name__ == "__main__":
    main()
