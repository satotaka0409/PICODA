#include "tone_synth.hpp"

namespace sound {

namespace {

// 1 声あたりの振幅 (32bit 左詰めのフルスケール 2^31 に対して -18dB)。3 声重ねてもあふれない
constexpr std::int32_t kAmplitude = 1 << 27;

void hook(void *self) { static_cast<ToneSynth *>(self)->on_half_done(); }

}  // namespace

void ToneSynth::attach(io::I2sOut &i2s) {
    i2s_ = &i2s;
    i2s.set_irq_hook(hook, this);
}

void ToneSynth::detach() {
    if (i2s_) i2s_->set_irq_hook(nullptr, nullptr);
    i2s_ = nullptr;
}

void ToneSynth::tone(unsigned ch, std::uint32_t freq_hz, std::uint32_t ms) {
    if (ch >= kVoices) return;
    Voice &v = voices_[ch];
    if (freq_hz == 0 || ms == 0) {
        v.remaining = 0;
        return;
    }
    // 位相は 2^32 で 1 周期。割り込みが途中で読んでも壊れないよう、remaining を最後に書く
    v.phase_inc = static_cast<std::uint32_t>((static_cast<std::uint64_t>(freq_hz) << 32) / kSampleRateHz);
    v.remaining = ms * (kSampleRateHz / 1000);
}

void ToneSynth::on_half_done() {
    if (!i2s_) return;
    const io::I2sOut::Half h = i2s_->poll();
    if (h == io::I2sOut::Half::kNone) return;

    std::int32_t *out = i2s_->buffer(h);
    for (std::size_t i = 0; i < io::I2sOut::kFramesPerHalf; ++i) {
        std::int32_t sum = 0;
        for (Voice &v : voices_) {
            if (v.remaining == 0) continue;
            v.phase += v.phase_inc;
            sum += (v.phase & 0x80000000u) ? kAmplitude : -kAmplitude;
            v.remaining = v.remaining - 1;
        }
        out[2 * i] = sum;
        out[2 * i + 1] = sum;
    }
    i2s_->commit(h);
}

}  // namespace sound
