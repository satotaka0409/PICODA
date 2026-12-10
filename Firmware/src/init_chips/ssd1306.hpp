#pragma once

#include <cstdint>

#include "i2c_master.hpp"

// SSD1306 搭載 128x64 OLED (ideaspark I2C 版)。I2C2 (PB10/PB11)。
namespace init_chips::ssd1306 {

constexpr I2cBus kBus = I2cBus::kI2c2;
constexpr std::uint8_t kI2cAddr = 0x3C;  // モジュール設定で 0x3D の場合あり

constexpr unsigned kWidth = 128;
constexpr unsigned kHeight = 64;
constexpr unsigned kPages = kHeight / 8;

// コントロールバイト
constexpr std::uint8_t kCtrlCommand = 0x00;
constexpr std::uint8_t kCtrlData = 0x40;

// コマンド
enum Cmd : std::uint8_t {
    kDisplayOff = 0xAE,
    kDisplayOn = 0xAF,
    kSetClockDiv = 0xD5,
    kSetMultiplex = 0xA8,
    kSetDisplayOffset = 0xD3,
    kSetStartLine = 0x40,
    kChargePump = 0x8D,
    kSetMemoryMode = 0x20,
    kSegRemapReverse = 0xA1,   // SEG127 → col0
    kComScanReverse = 0xC8,    // COM63 → COM0
    kSetComPins = 0xDA,
    kSetContrast = 0x81,
    kSetPrecharge = 0xD9,
    kSetVcomh = 0xDB,
    kResumeFromRam = 0xA4,
    kNormalDisplay = 0xA6,
    kSetPageStart = 0xB0,      // + page (0〜7)
    kSetColLow = 0x00,
    kSetColHigh = 0x10,
};

// コマンド引数
constexpr std::uint8_t kClockDivDefault = 0x80;
constexpr std::uint8_t kMultiplex64 = kHeight - 1;
constexpr std::uint8_t kChargePumpEnable = 0x14;
constexpr std::uint8_t kMemoryModePage = 0x02;
constexpr std::uint8_t kComPinsAltNoRemap = 0x12;
constexpr std::uint8_t kContrastDefault = 0xCF;
constexpr std::uint8_t kPrechargeDefault = 0xF1;
constexpr std::uint8_t kVcomhDefault = 0x40;

// 初期化して画面を消去し、表示を ON にする。ACK が無ければ false。
bool init();

// 1 ページ (8 行分、128 バイト) を転送する
bool write_page(unsigned page, const std::uint8_t *data);

bool clear();

}  // namespace init_chips::ssd1306
