#pragma once

#include <cstdint>

#include "usb_function.hpp"

// DAC / ADC モード用の USB Audio Class 2.0 機能 (2ch / 24bit PCM)。
//   再生 (PC → DAC): 等時 OUT (EP1) + フィードバック IN (EP2)。非同期モード
//   録音 (ADC → PC): 等時 IN (EP1)
//   サンプルレートは 44.1 / 48 / 88.2 / 96 / 176.4 / 192kHz (24bit)。
//   ハイスピード (480Mbps) 前提で、等時転送は 125us のマイクロフレームごとに 1 パケット (最大 150B)。
// 測定器モードなど別の機能は UsbFunction を継承して追加し、UsbDevice へ渡し替える。
namespace usb {

// アプリケーション側が実装する通知先。割り込みコンテキストから呼ばれる
class UsbAudioListener {
public:
    virtual ~UsbAudioListener() = default;
    virtual void on_playback_state(bool /*active*/) {}
    virtual void on_capture_state(bool /*active*/) {}
    virtual void on_sample_rate(std::uint32_t /*hz*/) {}
    virtual void on_volume(std::uint8_t /*percent*/) {}  // 0〜100
    virtual void on_mute(bool /*mute*/) {}
    // 再生データ (24bit リトルエンディアン、L/R 交互のパック形式)。1 マイクロフレームごとに受信する
    virtual void on_playback_data(const std::uint8_t * /*data*/, std::uint16_t /*len*/) {}
    // 録音データ (同形式) を buf に最大 bytes バイト書いて、書いたバイト数を返す。不足分は 0 で送る
    virtual std::uint16_t on_capture_data(std::uint8_t * /*buf*/, std::uint16_t /*bytes*/) { return 0; }
};

class UsbAudioDevice : public UsbFunction {
public:
    static constexpr std::uint8_t kEpPlayback = 0x01;  // OUT
    static constexpr std::uint8_t kEpCapture = 0x81;   // IN
    static constexpr std::uint8_t kEpFeedback = 0x82;  // IN
    static constexpr unsigned kBytesPerFrame = 6;         // 2ch x 24bit
    static constexpr std::uint32_t kUframesPerSec = 8000;  // ハイスピードのマイクロフレーム数/秒
    // 192kHz = 24 サンプル/マイクロフレーム = 144B。端数の繰り上がり (1 サンプル) を足した最大値
    static constexpr std::uint16_t kMaxPacket = 150;
    static constexpr std::uint32_t kRates[] = {44100, 48000, 88200, 96000, 176400, 192000};
    static constexpr unsigned kRateCount = sizeof(kRates) / sizeof(kRates[0]);

    explicit UsbAudioDevice(UsbAudioListener *listener = nullptr) : listener_(listener) {}
    void set_listener(UsbAudioListener *l) { listener_ = l; }

    std::uint32_t sample_rate() const { return rate_; }
    bool playback_active() const { return playback_; }
    bool capture_active() const { return capture_; }

    // フィードバック値 (1 マイクロフレーム = 125us あたりのサンプル数、Q16.16)。I2S の実レートから算出して渡す。
    // 例: 48kHz ちょうどなら 6 << 16
    void set_feedback(std::uint32_t q16_16) { feedback_ = q16_16; }

    // UsbFunction
    const std::uint8_t *device_descriptor(std::uint16_t &len) override;
    const std::uint8_t *config_descriptor(std::uint16_t &len) override;
    const char *string(std::uint8_t index) override;
    void on_bus_reset() override;
    void on_configured(std::uint8_t cfg) override;
    bool on_set_interface(std::uint8_t itf, std::uint8_t alt) override;
    std::uint8_t get_interface(std::uint8_t itf) override;
    ControlResult on_control_in(const SetupPacket &s, const std::uint8_t *&data, std::uint16_t &len) override;
    ControlResult on_control_out(const SetupPacket &s, const std::uint8_t *data, std::uint16_t len) override;
    void on_in_complete(std::uint8_t ep) override;
    void on_out_complete(std::uint8_t ep, const std::uint8_t *data, std::uint16_t len) override;

private:
    void stop_streams();
    void send_feedback();
    void send_capture_packet();
    bool set_rate(std::uint32_t hz);
    std::uint8_t volume_percent() const;

    UsbAudioListener *listener_;
    std::uint32_t rate_ = 48000;
    std::uint32_t feedback_ = 6u << 16;  // 48kHz / 8000
    std::int16_t volume_db256_ = -16128;  // 1/256 dB 単位 (初期は 30%)
    bool mute_ = false;
    bool playback_ = false;
    bool capture_ = false;
    std::uint32_t capture_acc_ = 0;  // 1 マイクロフレームあたりのサンプル数の端数 (rate/8000) を持ち越す

    std::uint8_t ctl_buf_[80];  // サンプルレートの RANGE 応答 (2 + 12 x 6 = 74B) が入る大きさ
    std::uint8_t cap_buf_[kMaxPacket];
    std::uint8_t fb_buf_[4];
};

}  // namespace usb
