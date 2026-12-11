#pragma once

#include <cstdint>

#include "../usb/usb_port.hpp"

namespace io {

// CH32V305 内蔵 USBHS (480Mbps、内蔵 PHY: PB6=DM / PB7=DP) のデバイスコントローラ。
// usb::UsbPort を実装する。インスタンスは 1 つだけで、割り込みハンドラから handle_irq() が呼ばれる。
//   - エンドポイントは EP1〜kMaxEndpoint (IN / OUT 独立)。バッファは内部に静的確保 (各 kEpBufSize)
//   - IN / OUT ともソフトウェアのダブルバッファ (各 2 面)
//   - IN: write() は送信中でももう 1 パケットだけ予約できる (3 つ目は false)
//   - OUT: 受信完了で DMA 先を反転してから on_out_complete() を呼ぶので、
//     コールバック中に次のパケットが来ても上書きされない (渡したバッファは次の OUT 完了まで有効)
//   - 基準クロックに HSE (8MHz) が必要。init() で HSE を起動する
//   - SOF 通知 (on_sof) は未対応
class UsbHs final : public usb::UsbPort {
public:
    static constexpr unsigned kMaxEndpoint = 4;
    static constexpr std::uint16_t kEpBufSize = 512;

    static UsbHs &instance();

    bool init(usb::UsbPortListener *listener) override;
    void connect() override;
    void disconnect() override;
    void set_address(std::uint8_t address) override;
    bool open_endpoint(std::uint8_t ep, usb::EpType type, std::uint16_t mps) override;
    void close_endpoint(std::uint8_t ep) override;
    bool write(std::uint8_t ep, const std::uint8_t *data, std::uint16_t len) override;
    void stall(std::uint8_t ep) override;

    // USBHS 割り込みハンドラから呼ぶ
    void handle_irq();

private:
    UsbHs() = default;

    void reset_endpoints();
    void on_setup();
    void on_token_in(unsigned ep);
    void on_token_out(unsigned ep, std::uint8_t status);

    usb::UsbPortListener *listener_ = nullptr;
    void start_tx(unsigned ep, std::uint16_t len);

    bool tx_busy_[kMaxEndpoint + 1] = {};
    bool tx_iso_[kMaxEndpoint + 1] = {};
    bool rx_iso_[kMaxEndpoint + 1] = {};
    // ダブルバッファ: tx_cur_ / rx_cur_ が現在ハードが使っている面
    std::uint8_t tx_cur_[kMaxEndpoint + 1] = {};
    std::uint8_t rx_cur_[kMaxEndpoint + 1] = {};
    bool tx_pending_[kMaxEndpoint + 1] = {};  // 反対面に次の送信データが待機中
    std::uint16_t tx_pending_len_[kMaxEndpoint + 1] = {};

    alignas(4) std::uint8_t ep0_buf_[usb::kEp0Size];
    alignas(4) std::uint8_t tx_buf_[kMaxEndpoint + 1][2][kEpBufSize];
    alignas(4) std::uint8_t rx_buf_[kMaxEndpoint + 1][2][kEpBufSize];
};

}  // namespace io
