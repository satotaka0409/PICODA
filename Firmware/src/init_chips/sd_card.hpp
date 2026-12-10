#pragma once

#include <cstdint>

// SD カード (SPI モード)。SPI1 を SPI Flash と共有、CS=PA4、検出=PB1。
namespace init_chips::sd_card {

// コマンド番号 (送信時は 0x40 を加える)
enum Cmd : std::uint8_t {
    kCmd0GoIdle = 0,
    kCmd8SendIfCond = 8,
    kCmd55AppCmd = 55,
    kCmd58ReadOcr = 58,
    kAcmd41SendOpCond = 41,
};
constexpr std::uint8_t kCmdStartBits = 0x40;

// 引数 / CRC (SPI モードで CRC が検証されるのは CMD0 と CMD8 のみ)
constexpr std::uint32_t kCmd8Arg = 0x000001AA;  // 2.7〜3.6V, チェックパターン 0xAA
constexpr std::uint8_t kCmd8CheckPattern = 0xAA;
constexpr std::uint32_t kAcmd41HcsArg = 1u << 30;
constexpr std::uint8_t kCrcCmd0 = 0x95;
constexpr std::uint8_t kCrcCmd8 = 0x87;
constexpr std::uint8_t kCrcDummy = 0x01;

// R1 レスポンス
constexpr std::uint8_t kR1Idle = 0x01;
constexpr std::uint8_t kR1Ready = 0x00;
constexpr std::uint8_t kR1IllegalCmd = 0x04;
constexpr std::uint8_t kR1NoResponse = 0xFF;

// OCR
constexpr std::uint32_t kOcrCcs = 1u << 30;  // 1=SDHC/SDXC (ブロックアドレス)

constexpr unsigned kDummyClockBytes = 10;  // 80 クロック (74 以上必要)
constexpr std::uint32_t kInitTimeoutMs = 1000;
constexpr unsigned kResponseRetry = 16;

enum class CardType : std::uint8_t { kNone, kSdV1, kSdV2, kSdhc };

struct Result {
    bool card_present_pin = false;  // SD_DET の生レベル (Low=true。極性はスロット依存)
    CardType type = CardType::kNone;
    bool ok() const { return type != CardType::kNone; }
};

// 検出ピンを設定し、SPI モードで初期化 (CMD0 → CMD8 → ACMD41 → CMD58) する。
// 初期化後は SPI1 を高速クロックに切り替える。カードが無い/失敗なら type=kNone。
Result init();

}  // namespace init_chips::sd_card
