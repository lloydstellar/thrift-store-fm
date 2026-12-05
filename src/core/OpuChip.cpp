// PSS-480 "OPU" (YM3420) FM model on top of ymfm (BSD-3-Clause, Aaron Giles).
//
// Register layout as written by the PSS-480 firmware (see docs/opu-model.md):
//
//   08          -xxxx--- key on: bits 3/4 = even channel of the pair,
//                        bits 5/6 = odd channel of the pair
//               -----xxx pair (channel >> 1)
//   0A-0B       timer period (0A bits 7-6 select one of four timers)
//   0C-0F       timer control / acknowledge (not modelled)
//   10-15       written as 0x05 at init, function unknown
//   16, 17, 1E  LFO: 16 = rate, 17 = depth (bit 7: 1 = PM, 0 = AM),
//               1E = waveform; the firmware writes 2E, 0B/9F and 02 once.
//               Stored but not used yet: the rate scale is unknown.
//
//   Channel registers, address = base + (channel >> 1), data bit 7 selects
//   the odd channel of the pair:
//   18-1F       -xxx---- PM sensitivity
//               ------xx AM sensitivity
//   20-27       -x------ always set by the firmware (treated as output enable)
//               --xxx--- feedback
//   28-2F       ---xxxxx F-number bits 6-10
//   30-37       --xxxxxx F-number bits 0-5
//   38-3F       -xx----- F-number bits 11-12
//               ---xxx-- block
//
//   Operator registers, address = base + slot, slot = (ch >> 1) | ((ch & 1) << 4),
//   carrier slot = modulator slot + 8:
//   40-5F       xxxx---- DT1 (bit 7 = sign)
//               ----xxxx multiple
//   60-7F       x------- reverb (set by the REVERB button on both operators)
//               -xxxxxxx total level
//   80-9F       xx------ rate key scaling
//               --xxxxxx attack rate
//   A0-BF       x------- AM enable
//               -x------ DT2 (+600 cents)
//               --xxxxxx decay 1 rate
//   C0-DF       xx------ waveform (sine, sine^2, half sine, half sine^2)
//               --xxxxxx decay 2 rate
//   E0-FF       xxxx---- decay 1 level
//               ----xxxx release rate

#include "OpuChip.h"

#include "ymfm.h"
#include "ymfm_fm.h"
#include "ymfm_fm.ipp"

#include <algorithm>
#include <cmath>

namespace ymfm
{
class opu_registers : public fm_registers_base
{
public:
    static constexpr uint32_t OUTPUTS = 1;
    static constexpr uint32_t CHANNELS = 12;
    static constexpr uint32_t ALL_CHANNELS = (1 << CHANNELS) - 1;
    static constexpr uint32_t OPERATORS = CHANNELS * 2;
    static constexpr uint32_t WAVEFORMS = 4;
    static constexpr uint32_t REGISTERS = 0x200;
    static constexpr uint32_t REG_MODE = 0x1ff; // no timers modelled
    static constexpr uint32_t DEFAULT_PRESCALE = 4; // 5.5 MHz / (4 * 24) = 57291.67 Hz
    static constexpr uint32_t EG_CLOCK_DIVIDER = 3;
    static constexpr bool EG_HAS_REVERB = true;
    static constexpr bool MODULATOR_DELAY = false;
    static constexpr uint32_t CSM_TRIGGER_MASK = 0;
    static constexpr uint8_t STATUS_TIMERA = 0;
    static constexpr uint8_t STATUS_TIMERB = 0;
    static constexpr uint8_t STATUS_BUSY = 0x80;
    static constexpr uint8_t STATUS_IRQ = 0;

    // internal register addresses; channel registers are unpacked per channel
    static constexpr uint32_t CH_LFO = 0x100;
    static constexpr uint32_t CH_FB = 0x110;
    static constexpr uint32_t CH_FHI = 0x120;
    static constexpr uint32_t CH_FLO = 0x130;
    static constexpr uint32_t CH_BLK = 0x140;
    static constexpr uint32_t KEYON_INTERNAL = 0x1f0; // data: channel | opmask << 4

    opu_registers()
    {
        // waveforms 0-3 as on the OPZ: sine, sine^2, half sine, half sine^2
        for (uint32_t index = 0; index < WAVEFORM_LENGTH; index++)
            m_waveform[0][index] = abs_sin_attenuation(index) | (bitfield(index, 9) << 15);
        uint16_t zeroval = m_waveform[0][0];
        for (uint32_t index = 0; index < WAVEFORM_LENGTH; index++)
            m_waveform[1][index] = std::min<uint16_t>(2 * (m_waveform[0][index] & 0x7fff), zeroval) | (bitfield(index, 9) << 15);
        for (uint32_t index = 0; index < WAVEFORM_LENGTH; index++)
        {
            m_waveform[2][index] = bitfield(index, 9) ? zeroval : m_waveform[0][index];
            m_waveform[3][index] = bitfield(index, 9) ? zeroval : m_waveform[1][index];
        }
    }

    void reset()
    {
        std::fill_n(&m_regdata[0], REGISTERS, 0);
        m_lfo_phase = 0;
        m_lfo_am = 0;
    }

    void save_restore(ymfm_saved_state &state)
    {
        state.save_restore(m_lfo_phase);
        state.save_restore(m_lfo_am);
        state.save_restore(m_regdata);
    }

    static constexpr uint32_t channel_offset(uint32_t chnum) { return chnum; }

    static constexpr uint32_t operator_offset(uint32_t opnum)
    {
        uint32_t ch = opnum >> 1;
        return (ch >> 1) | ((ch & 1) << 4) | ((opnum & 1) << 3);
    }

    struct operator_mapping { uint32_t chan[CHANNELS]; };
    void operator_map(operator_mapping &dest) const
    {
        for (uint32_t ch = 0; ch < CHANNELS; ch++)
            dest.chan[ch] = operator_list(uint8_t(ch * 2), uint8_t(ch * 2 + 1));
    }

    bool write(uint16_t index, uint8_t data, uint32_t &channel, uint32_t &opmask)
    {
        if (index == KEYON_INTERNAL)
        {
            channel = bitfield(data, 0, 4);
            opmask = bitfield(data, 4, 2);
            return true;
        }
        if (index >= 0x18 && index < 0x40)
        {
            uint32_t group = (index - 0x18) >> 3;
            uint32_t ch = ((index & 7) << 1) | bitfield(data, 7);
            if (ch < CHANNELS)
                m_regdata[CH_LFO + group * 0x10 + ch] = data & 0x7f;
            return false;
        }
        if (index < REGISTERS)
            m_regdata[index] = data;
        return false;
    }

    // no timers
    uint32_t timer_a_value() const { return 0; }
    uint32_t timer_b_value() const { return 0; }
    uint32_t csm() const { return 0; }
    uint32_t reset_timer_b() const { return 0; }
    uint32_t reset_timer_a() const { return 0; }
    uint32_t enable_timer_b() const { return 0; }
    uint32_t enable_timer_a() const { return 0; }
    uint32_t load_timer_b() const { return 0; }
    uint32_t load_timer_a() const { return 0; }

    // LFO: triangle, rate set by the model (the chip register is unknown)
    void set_lfo_rate(double hz, double sample_rate)
    {
        m_lfo_step = uint32_t(std::lround(hz / sample_rate * 4294967296.0));
    }

    int32_t clock_noise_and_lfo()
    {
        m_lfo_phase += m_lfo_step;
        uint32_t pos = m_lfo_phase >> 22; // 0..1023

        // AM: 0..63 triangle starting at 0
        uint32_t tri = (pos < 512) ? pos : 1023 - pos;
        m_lfo_am = uint8_t(tri >> 3);

        // PM: -7..7 triangle starting at 0, rising
        int32_t pm;
        if (pos < 256)
            pm = int32_t(pos);
        else if (pos < 768)
            pm = 512 - int32_t(pos);
        else
            pm = int32_t(pos) - 1024;
        return (pm * 7) / 256;
    }

    void reset_lfo() { m_lfo_phase = 0; }

    uint32_t lfo_am_offset(uint32_t choffs) const
    {
        uint32_t ams = ch_lfo_am_sens(choffs);
        return (ams == 0) ? 0 : (uint32_t(m_lfo_am) << (ams - 1));
    }

    uint32_t noise_state() const { return 0; }

    // per-channel registers
    uint32_t ch_output_any(uint32_t choffs) const { return byte(CH_FB, 6, 1, choffs); }
    uint32_t ch_output_0(uint32_t choffs) const { return byte(CH_FB, 6, 1, choffs); }
    uint32_t ch_output_1(uint32_t) const { return 0; }
    uint32_t ch_output_2(uint32_t) const { return 0; }
    uint32_t ch_output_3(uint32_t) const { return 0; }
    uint32_t ch_feedback(uint32_t choffs) const { return byte(CH_FB, 3, 3, choffs); }
    uint32_t ch_algorithm(uint32_t) const { return 0; } // one fixed algorithm: op1 -> op2
    uint32_t ch_lfo_pm_sens(uint32_t choffs) const { return byte(CH_LFO, 4, 3, choffs); }
    uint32_t ch_lfo_am_sens(uint32_t choffs) const { return byte(CH_LFO, 0, 2, choffs); }
    uint32_t ch_block(uint32_t choffs) const { return byte(CH_BLK, 2, 3, choffs); }
    uint32_t ch_fnum(uint32_t choffs) const
    {
        return (byte(CH_BLK, 5, 2, choffs) << 11) | (byte(CH_FHI, 0, 5, choffs) << 6) | byte(CH_FLO, 0, 6, choffs);
    }

    // per-operator registers
    uint32_t op_detune(uint32_t opoffs) const { return byte(0x40, 4, 4, opoffs); }
    uint32_t op_multiple(uint32_t opoffs) const { return byte(0x40, 0, 4, opoffs); }
    uint32_t op_total_level(uint32_t opoffs) const { return byte(0x60, 0, 7, opoffs); }
    uint32_t op_reverb(uint32_t opoffs) const { return byte(0x60, 7, 1, opoffs); }
    uint32_t op_ksr(uint32_t opoffs) const { return byte(0x80, 6, 2, opoffs); }
    uint32_t op_attack_rate(uint32_t opoffs) const { return byte(0x80, 0, 6, opoffs); }
    uint32_t op_lfo_am_enable(uint32_t opoffs) const { return byte(0xa0, 7, 1, opoffs); }
    uint32_t op_detune2(uint32_t opoffs) const { return byte(0xa0, 6, 1, opoffs); }
    uint32_t op_decay_rate(uint32_t opoffs) const { return byte(0xa0, 0, 6, opoffs); }
    uint32_t op_waveform(uint32_t opoffs) const { return byte(0xc0, 6, 2, opoffs); }
    uint32_t op_sustain_rate(uint32_t opoffs) const { return byte(0xc0, 0, 6, opoffs); }
    uint32_t op_sustain_level(uint32_t opoffs) const { return byte(0xe0, 4, 4, opoffs); }
    uint32_t op_release_rate(uint32_t opoffs) const { return byte(0xe0, 0, 4, opoffs); }

    // 5-bit OPM-style keycode (block + quarter octave) for detune and KSR
    static uint32_t keycode(uint32_t block, uint32_t fnum)
    {
        // quarter-octave boundaries at C#, E, G and A# of the firmware F-number table
        uint32_t note;
        if (fnum >= 4267) note = 3;
        else if (fnum >= 3588) note = 2;
        else if (fnum >= 3017) note = 1;
        else if (fnum >= 2536) note = 0;
        else
            return (block == 0) ? 0 : ((block - 1) << 2) | 3;
        return (block << 2) | note;
    }

    void cache_operator_data(uint32_t choffs, uint32_t opoffs, opdata_cache &cache)
    {
        cache.waveform = &m_waveform[op_waveform(opoffs)][0];

        uint32_t block = ch_block(choffs);
        uint32_t fnum = ch_fnum(choffs);
        cache.block_freq = (block << 13) | fnum;
        uint32_t kc = keycode(block, fnum);

        // DT1 is sign + 3 bits; magnitudes above 3 are built from smaller
        // detunes, the same guess ymfm makes for the OPQ
        uint32_t dt = op_detune(opoffs);
        int32_t mag = int32_t(dt & 7);
        int32_t adjust = (mag / 3) * detune_adjustment(3, kc) + detune_adjustment(uint32_t(mag % 3), kc);
        cache.detune = bitfield(dt, 3) ? -adjust : adjust;

        // multiple as x.1: 0 means 0.5
        uint32_t mul = op_multiple(opoffs);
        cache.multiple = (mul == 0) ? 1 : mul * 2;

        if (ch_lfo_pm_sens(choffs) == 0)
            cache.phase_step = compute_phase_step(choffs, opoffs, cache, 0);
        else
            cache.phase_step = opdata_cache::PHASE_STEP_DYNAMIC;

        cache.total_level = op_total_level(opoffs) << 3;

        cache.eg_sustain = op_sustain_level(opoffs);
        cache.eg_sustain |= (cache.eg_sustain + 1) & 0x10;
        cache.eg_sustain <<= 5;

        // rates are 6 bits on this chip, so no doubling as on the OPM
        uint32_t ksrval = kc >> (op_ksr(opoffs) ^ 3);
        cache.eg_rate[EG_ATTACK] = effective_rate(op_attack_rate(opoffs), ksrval);
        cache.eg_rate[EG_DECAY] = effective_rate(op_decay_rate(opoffs), ksrval);
        cache.eg_rate[EG_SUSTAIN] = effective_rate(op_sustain_rate(opoffs), ksrval);
        cache.eg_rate[EG_RELEASE] = effective_rate(op_release_rate(opoffs) * 4 + 2, ksrval);
        // REVERB: like ymfm's OPQ, the release switches to a slow rate once it
        // passes -18 dB; the rate itself is a guess
        cache.eg_rate[EG_REVERB] = op_reverb(opoffs) ? 5 * 4 : cache.eg_rate[EG_RELEASE];
        cache.eg_shift = 0;
    }

    uint32_t compute_phase_step(uint32_t choffs, uint32_t opoffs, opdata_cache const &cache, int32_t lfo_raw_pm)
    {
        uint32_t fnum = bitfield(cache.block_freq, 0, 13);
        uint32_t pms = ch_lfo_pm_sens(choffs);
        if (pms != 0)
        {
            // OPN-style PM on the top 7 bits; the 13-bit F-number has two
            // more LSBs than the OPN's 11 bits, hence the factor 4
            fnum += 4 * opn_lfo_pm_phase_adjustment(bitfield(fnum, 6, 7), pms, lfo_raw_pm);
            fnum &= 0x1fff;
        }

        // 13-bit F-number on a 23-bit phase: (fnum << block) >> 3 in 10.10 units
        uint32_t block = bitfield(cache.block_freq, 13, 3);
        int32_t phase_step = int32_t((fnum << block) >> 3) + cache.detune;
        if (phase_step < 0)
            phase_step = 0;

        // DT2: +600 cents
        if (op_detune2(opoffs))
            phase_step = (phase_step * 181) >> 7;

        return (uint32_t(phase_step) * cache.multiple) >> 1;
    }

    std::string log_keyon(uint32_t choffs, uint32_t opoffs)
    {
        char buffer[128];
        snprintf(buffer, sizeof(buffer), "ch%u op%02X blk=%u fnum=%u tl=%u ar=%u",
            choffs, opoffs, ch_block(choffs), ch_fnum(choffs), op_total_level(opoffs), op_attack_rate(opoffs));
        return buffer;
    }

protected:
    uint32_t byte(uint32_t offset, uint32_t start, uint32_t count, uint32_t extra_offset = 0) const
    {
        return bitfield(m_regdata[offset + extra_offset], int(start), int(count));
    }

    uint32_t m_lfo_phase = 0;
    uint32_t m_lfo_step = 0;
    uint8_t m_lfo_am = 0;
    uint8_t m_regdata[REGISTERS] = {};
    uint16_t m_waveform[WAVEFORMS][WAVEFORM_LENGTH];
};
} // namespace ymfm

namespace pss
{
namespace
{
class NullInterface : public ymfm::ymfm_interface
{
};
} // namespace

struct OpuChip::Impl
{
    NullInterface intf;
    ymfm::fm_engine_base<ymfm::opu_registers> fm { intf };
};

OpuChip::OpuChip() : impl(std::make_unique<Impl>())
{
    reset();
}

OpuChip::~OpuChip() = default;

void OpuChip::reset()
{
    impl->fm.reset();
    setLfoRateHz(5.6);
}

OpuChip::VoiceState OpuChip::voiceState(int channel) const
{
    auto& regs = impl->fm.regs();
    const uint32_t ch = uint32_t(channel);
    // phase step at multiple 1 in 10.10 units, as compute_phase_step
    const uint32_t step = (regs.ch_fnum(ch) << regs.ch_block(ch)) >> 3;
    // envelope attenuation in 4.6 format: 64 steps per 6 dB
    const uint32_t att = impl->fm.debug_operator(ch * 2 + 1)->debug_eg_attenuation();
    return { double(step) * sampleRate() / double(1 << 20), std::exp2(-float(att) / 64.0f) };
}

double OpuChip::sampleRate() const
{
    return kClockHz / double(ymfm::opu_registers::DEFAULT_PRESCALE * ymfm::opu_registers::OPERATORS);
}

void OpuChip::write(uint8_t reg, uint8_t data)
{
    using regs = ymfm::opu_registers;
    if (onWrite)
        onWrite(reg, data);
    if (reg == 0x08)
    {
        // one write keys both channels of a pair
        uint8_t pair = data & 7;
        uint8_t even = (data >> 3) & 3;
        uint8_t odd = (data >> 5) & 3;
        if (pair * 2 < kChannels)
            impl->fm.write(regs::KEYON_INTERNAL, uint8_t((pair * 2) | (even << 4)));
        if (pair * 2 + 1 < kChannels)
            impl->fm.write(regs::KEYON_INTERNAL, uint8_t((pair * 2 + 1) | (odd << 4)));
        return;
    }
    impl->fm.write(reg, data);
}

void OpuChip::generate(int32_t* out, int n)
{
    ymfm::ymfm_output<1> sample;
    for (int i = 0; i < n; ++i)
    {
        impl->fm.clock(ymfm::opu_registers::ALL_CHANNELS);
        impl->fm.output(sample.clear(), 0, 32767, ymfm::opu_registers::ALL_CHANNELS);
        out[i] = std::clamp(sample.data[0], -32768, 32767);
    }
}

void OpuChip::setLfoRateHz(double hz)
{
    impl->fm.regs().set_lfo_rate(hz, sampleRate());
    impl->fm.invalidate_caches();
}
} // namespace pss
