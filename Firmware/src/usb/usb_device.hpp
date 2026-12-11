#pragma once

#include <cstdint>

#include "usb_function.hpp"
#include "usb_port.hpp"

namespace usb {

// USB デバイスの共通部分 (列挙と EP0 の制御転送)。
// 標準リクエストを処理し、機能固有の部分は UsbFunction へ委譲する。
// 使い方: UsbDevice dev(port); dev.start(audio_function);
//   モード切替: dev.stop() → dev.start(別の UsbFunction) で再列挙する
class UsbDevice : public UsbPortListener {
public:
    enum class State : std::uint8_t { kDetached, kDefault, kAddressed, kConfigured };

    explicit UsbDevice(UsbPort &port) : port_(port) {}

    // fn を機能として接続する (ホストから見えるようになる)
    bool start(UsbFunction &fn);
    // 切り離す (ホストからはデバイスが抜けたように見える)
    void stop();

    State state() const { return state_; }
    bool configured() const { return state_ == State::kConfigured; }

    // UsbPortListener
    void on_bus_reset() override;
    void on_setup(const SetupPacket &s) override;
    void on_in_complete(std::uint8_t ep) override;
    void on_out_complete(std::uint8_t ep, const std::uint8_t *data, std::uint16_t len) override;
    void on_sof() override;

private:
    enum class Ep0Phase : std::uint8_t { kIdle, kDataIn, kDataOut, kStatusIn };

    bool handle_standard(const SetupPacket &s, const std::uint8_t *&data, std::uint16_t &len);
    bool handle_get_descriptor(const SetupPacket &s, const std::uint8_t *&data, std::uint16_t &len);
    void send_control_data(const std::uint8_t *data, std::uint16_t len);
    void send_next_chunk();
    void send_status();
    void stall_ep0();

    UsbPort &port_;
    UsbFunction *fn_ = nullptr;
    State state_ = State::kDetached;
    Ep0Phase phase_ = Ep0Phase::kIdle;
    SetupPacket setup_{};

    // EP0 IN データステージ
    const std::uint8_t *tx_ptr_ = nullptr;
    std::uint16_t tx_len_ = 0;
    std::uint16_t tx_sent_ = 0;
    bool tx_zlp_pending_ = false;

    // EP0 OUT データステージ (SET_CUR 等の短いデータのみ)
    std::uint8_t rx_buf_[kEp0Size];
    std::uint16_t rx_len_ = 0;

    std::uint8_t pending_address_ = 0;
    bool address_pending_ = false;
    std::uint8_t config_ = 0;
    std::uint8_t scratch_[64];  // 小さな応答 / 文字列ディスクリプタの組み立て用
};

}  // namespace usb
