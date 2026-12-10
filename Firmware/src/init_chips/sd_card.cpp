#include "sd_card.hpp"

#include "../board.hpp"
#include "pins.hpp"
#include "spi1.hpp"

namespace init_chips::sd_card {
namespace {

void select() {
    hw::gpio_write(pins::kFlashCsPort, pins::kFlashCsPin, true);  // Flash は必ず非選択
    hw::gpio_write(pins::kSdCsPort, pins::kSdCsPin, false);
}

void deselect() {
    hw::gpio_write(pins::kSdCsPort, pins::kSdCsPin, true);
    spi1_transfer(0xFF);  // カードの出力を解放するための追加クロック
}

// コマンド送信。R1 を返す (応答なしは 0xFF)。CS は呼び出し側で制御する。
std::uint8_t send_cmd(std::uint8_t cmd, std::uint32_t arg, std::uint8_t crc) {
    spi1_transfer(0xFF);
    const std::uint8_t frame[6] = {
        static_cast<std::uint8_t>(kCmdStartBits | cmd), static_cast<std::uint8_t>(arg >> 24),
        static_cast<std::uint8_t>(arg >> 16),           static_cast<std::uint8_t>(arg >> 8),
        static_cast<std::uint8_t>(arg),                 crc};
    spi1_write(frame, sizeof frame);

    std::uint8_t r1 = kR1NoResponse;
    for (unsigned i = 0; i < kResponseRetry && r1 == kR1NoResponse; ++i) r1 = spi1_transfer(0xFF);
    return r1;
}

std::uint8_t send_acmd(std::uint8_t cmd, std::uint32_t arg) {
    const std::uint8_t r1 = send_cmd(kCmd55AppCmd, 0, kCrcDummy);
    if (r1 > kR1Idle) return r1;
    return send_cmd(cmd, arg, kCrcDummy);
}

std::uint32_t read_u32_be() {
    std::uint32_t v = 0;
    for (int i = 0; i < 4; ++i) v = (v << 8) | spi1_transfer(0xFF);
    return v;
}

}  // namespace

Result init() {
    Result res;

    hw::gpio_config(pins::kSdDetPort, pins::kSdDetPin, hw::kGpioInPull);
    hw::gpio_write(pins::kSdDetPort, pins::kSdDetPin, true);  // プルアップ
    res.card_present_pin = !(hw::reg(hw::gpio_base(pins::kSdDetPort) + 0x08) &
                             (1u << pins::kSdDetPin));  // INDR

    spi1_init(Spi1Clock::kPclkDiv32);  // 初期化中は 400kHz 以下

    // CS=High で 74 クロック以上送ってカードを SPI モードへ
    hw::gpio_write(pins::kSdCsPort, pins::kSdCsPin, true);
    hw::gpio_write(pins::kFlashCsPort, pins::kFlashCsPin, true);
    for (unsigned i = 0; i < kDummyClockBytes; ++i) spi1_transfer(0xFF);

    select();
    if (send_cmd(kCmd0GoIdle, 0, kCrcCmd0) != kR1Idle) {
        deselect();
        return res;
    }

    bool v2 = false;
    const std::uint8_t r8 = send_cmd(kCmd8SendIfCond, kCmd8Arg, kCrcCmd8);
    if (r8 == kR1Idle) {
        const std::uint32_t r7 = read_u32_be();
        if ((r7 & 0xFF) != kCmd8CheckPattern) {
            deselect();
            return res;
        }
        v2 = true;
    } else if (!(r8 & kR1IllegalCmd)) {
        deselect();
        return res;
    }

    // ACMD41 で初期化完了 (R1=0) を待つ
    bool ready = false;
    for (std::uint32_t ms = 0; ms < kInitTimeoutMs; ++ms) {
        if (send_acmd(kAcmd41SendOpCond, v2 ? kAcmd41HcsArg : 0) == kR1Ready) {
            ready = true;
            break;
        }
        board::delay_ms(1);
    }
    if (!ready) {
        deselect();
        return res;
    }

    res.type = v2 ? CardType::kSdV2 : CardType::kSdV1;
    if (v2 && send_cmd(kCmd58ReadOcr, 0, kCrcDummy) == kR1Ready) {
        if (read_u32_be() & kOcrCcs) res.type = CardType::kSdhc;
    }
    deselect();

    spi1_init(Spi1Clock::kPclkDiv2);  // 初期化後は高速化
    return res;
}

}  // namespace init_chips::sd_card
