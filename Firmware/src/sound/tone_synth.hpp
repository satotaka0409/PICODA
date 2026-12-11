#pragma once

#include <cstdint>

#include "../io/i2s_out.hpp"

// ゲーム用の簡易シンセ (矩形波 3 声)。I2sOut の面の通知 (DMA 割り込み) のたびに空き面を埋めるので、
// メインループが画面転送などで止まっていても音が途切れない。
// サンプルレートは TAC5112 側の設定 (kSampleRateHz) に合わせること。
namespace sound {

class ToneSynth {
public:
    static constexpr unsigned kVoices = 3;
    static constexpr std::uint32_t kSampleRateHz = 48000;

    // フックを登録する。I2sOut は init() 済みで、start() の前でも後でもよい
    void attach(io::I2sOut &i2s);
    void detach();

    // ch (0〜2) の声を freq_hz で ms ミリ秒鳴らす。freq_hz = 0 で止める。範囲外の ch は無視する
    void tone(unsigned ch, std::uint32_t freq_hz, std::uint32_t ms);

    // I2sOut のフックから呼ばれる (内部用)
    void on_half_done();

private:
    struct Voice {
        volatile std::uint32_t phase_inc = 0;
        volatile std::uint32_t remaining = 0;  // 残りサンプル数
        std::uint32_t phase = 0;
    };

    io::I2sOut *i2s_ = nullptr;
    Voice voices_[kVoices];
};

}  // namespace sound
