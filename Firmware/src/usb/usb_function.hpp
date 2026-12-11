#pragma once

#include <cstdint>

#include "usb_defs.hpp"
#include "usb_port.hpp"

namespace usb {

enum class ControlResult : std::uint8_t { kOk, kStall };

// USB の「機能」(オーディオ、測定器など) の基底クラス。
// UsbDevice は列挙 (標準リクエスト) を担当し、機能固有の内容はこのクラスへ委譲する。
// 動作モードを切り替えるときは別の UsbFunction を UsbDevice に渡して再列挙する。
// コールバックは割り込みコンテキストから呼ばれる
class UsbFunction {
public:
    virtual ~UsbFunction() = default;

    // --- ディスクリプタ (static な配列を返す) ---
    virtual const std::uint8_t *device_descriptor(std::uint16_t &len) = 0;
    virtual const std::uint8_t *config_descriptor(std::uint16_t &len) = 0;
    // 文字列 (ASCII)。index 0 は言語 ID なので呼ばれない。無ければ nullptr
    virtual const char *string(std::uint8_t index) = 0;

    // --- 状態通知 ---
    virtual void on_bus_reset() {}
    // SET_CONFIGURATION。cfg=0 は未構成に戻る。エンドポイントは必要に応じて port() で開閉する
    virtual void on_configured(std::uint8_t /*cfg*/) {}
    // SET_INTERFACE。受け付けられなければ false (STALL を返す)
    virtual bool on_set_interface(std::uint8_t /*itf*/, std::uint8_t /*alt*/) { return false; }
    virtual std::uint8_t get_interface(std::uint8_t /*itf*/) { return 0; }

    // --- クラス / ベンダリクエスト (EP0) ---
    // デバイス → ホスト: data / len に返すデータを設定する (次のリクエストまで有効にしておく)
    virtual ControlResult on_control_in(const SetupPacket & /*setup*/, const std::uint8_t *& /*data*/,
                                        std::uint16_t & /*len*/) {
        return ControlResult::kStall;
    }
    // ホスト → デバイス: データステージ受信後 (データなしなら len=0) に呼ばれる
    virtual ControlResult on_control_out(const SetupPacket & /*setup*/, const std::uint8_t * /*data*/,
                                         std::uint16_t /*len*/) {
        return ControlResult::kStall;
    }

    // --- データエンドポイント ---
    virtual void on_in_complete(std::uint8_t /*ep*/) {}
    virtual void on_out_complete(std::uint8_t /*ep*/, const std::uint8_t * /*data*/, std::uint16_t /*len*/) {}
    virtual void on_sof() {}

    // UsbDevice が start() で設定する
    void attach(UsbPort *port) { port_ = port; }

protected:
    UsbPort *port() { return port_; }

private:
    UsbPort *port_ = nullptr;
};

}  // namespace usb
