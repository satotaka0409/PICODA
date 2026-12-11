#pragma once

#include <cstdint>

#include "usb_defs.hpp"

namespace usb {

// USB ペリフェラルからの通知を受ける側 (UsbDevice が実装する)。
// ドライバの割り込みコンテキストから呼ばれるので、処理は軽く保つこと
class UsbPortListener {
public:
    virtual ~UsbPortListener() = default;
    virtual void on_bus_reset() = 0;
    virtual void on_setup(const SetupPacket &setup) = 0;
    // IN パケットをホストが受け取った (次のパケットを write() してよい)
    virtual void on_in_complete(std::uint8_t ep) = 0;
    // OUT パケットを受信した。data はコールバックの間だけ有効
    virtual void on_out_complete(std::uint8_t ep, const std::uint8_t *data, std::uint16_t len) = 0;
    virtual void on_sof() {}
    virtual void on_suspend() {}
    virtual void on_resume() {}
};

// USB デバイスコントローラの抽象。SoC 固有の実装 (例: CH32V305 の USBHS) がこれを継承する。
// EP0 (制御) はコントローラ初期化時に自動で開き、SETUP を on_setup() で通知する
class UsbPort {
public:
    virtual ~UsbPort() = default;

    virtual bool init(UsbPortListener *listener) = 0;
    virtual void connect() = 0;     // D+ プルアップを有効にしてホストに接続を見せる
    virtual void disconnect() = 0;  // 切り離す (モード切替時の再列挙に使う)
    virtual void set_address(std::uint8_t address) = 0;

    // ep はアドレス (bit7=IN)。mps は最大パケットサイズ
    virtual bool open_endpoint(std::uint8_t ep, EpType type, std::uint16_t mps) = 0;
    virtual void close_endpoint(std::uint8_t ep) = 0;

    // IN エンドポイントへ 1 パケット送信を予約する (data は内部バッファへコピーされる)。
    // 前のパケットが未送信なら false。len=0 でゼロ長パケット
    virtual bool write(std::uint8_t ep, const std::uint8_t *data, std::uint16_t len) = 0;
    virtual void stall(std::uint8_t ep) = 0;
};

}  // namespace usb
