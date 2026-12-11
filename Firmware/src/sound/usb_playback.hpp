#pragma once

#include <cstdint>

#include "../io/i2s_out.hpp"
#include "../usb/usb_audio.hpp"

// USB 再生 (PC → DAC) と I2S 送信をつなぐ橋渡し。
// I2S (TAC5112 側のクロック) がマスターで、USB は非同期モード (フィードバック付き) で追従する。
//   USB 受信 (割り込み)  → リングバッファ → service() (メインループ) → I2sOut の空き面
// リングの充填量を kTargetFrames に保つようにフィードバック値を毎マイクロフレーム更新する。
// 充填量が目標より多ければ PC へ送る量を減らし、少なければ増やす。
//   - 開始時や枯渇後は、目標量が溜まるまで無音を出す (プリバッファ)
//   - 枯渇 (underrun) / 溢れ (overrun) は回数を数える
// 使い方: UsbAudioDevice::set_listener(&playback) とし、メインループで service(i2s) を呼ぶ
namespace sound {

class UsbPlayback final : public usb::UsbAudioListener {
public:
    static constexpr std::uint32_t kRingFrames = 2048;  // 2 のべき乗。192kHz で約 10.7ms
    static constexpr std::uint32_t kTargetFrames = kRingFrames / 2;

    explicit UsbPlayback(usb::UsbAudioDevice &device);

    // メインループから呼ぶ。I2sOut の空き面があればリングから埋める (なければ何もしない)
    void service(io::I2sOut &i2s);

    std::uint32_t underruns() const { return underruns_; }
    std::uint32_t overruns() const { return overruns_; }

    // UsbAudioListener (割り込みコンテキスト)
    void on_playback_state(bool active) override;
    void on_sample_rate(std::uint32_t hz) override;
    void on_playback_data(const std::uint8_t *data, std::uint16_t len) override;

private:
    void update_feedback(std::uint32_t fill);
    void fill_half(io::I2sOut &i2s, io::I2sOut::Half h);

    usb::UsbAudioDevice &device_;

    // 1 フレーム = L, R の 2 サンプル (24bit を上位に左詰めした 32bit)
    std::int32_t ring_[kRingFrames * 2] = {};
    volatile std::uint32_t head_ = 0;  // 書き込み側 (USB 割り込み) だけが更新する、通し番号のフレーム数
    volatile std::uint32_t tail_ = 0;  // 読み出し側 (service) だけが更新する
    volatile bool flush_ = false;      // 再生開始時にリングを捨てる要求 (service が処理する)
    bool prebuffering_ = true;

    std::uint32_t nominal_ = 6u << 16;  // 公称のフィードバック値 (Q16.16、1 マイクロフレームあたりのサンプル数)
    std::int32_t fill_avg_q8_ = 0;      // 充填量 (フレーム) の移動平均、Q8
    volatile std::uint32_t underruns_ = 0;
    volatile std::uint32_t overruns_ = 0;
};

}  // namespace sound
