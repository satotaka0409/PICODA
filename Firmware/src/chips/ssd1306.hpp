#pragma once

#include <cstdint>

#include "../io/i2c_master.hpp"

// SSD1306 / SSD1309 搭載 128x64 OLED (ideaspark I2C 版)。I2C2 (PB10/PB11)。
// 両者は表示 RAM とページアドレッシングが共通で、初期化だけが異なる
// (SSD1309 は内蔵チャージポンプなし・コマンドロック解除あり)。
namespace chips::ssd1306 {

enum class Driver : std::uint8_t {
    kSsd1306,
    kSsd1309,
};

constexpr io::I2cBus kBus = io::I2cBus::kI2c2;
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
    kSetCommandLock = 0xFD,    // SSD1309 のみ
    kActivateScroll = 0x2F,
    kDeactivateScroll = 0x2E,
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
constexpr std::uint8_t kVcomhSsd1309 = 0x34;
constexpr std::uint8_t kUnlockCommands = 0x12;  // SSD1309 のコマンドロック解除 (0xFD の引数)

// 初期化して画面を消去し、表示を ON にする。ACK が無ければ false。
// SSD1306 と SSD1309 は I2C 上で判別できないため、搭載品を driver で指定する。
bool init(Driver driver = Driver::kSsd1306);

// 1 ページ (8 行分、128 バイト) を転送する
bool write_page(unsigned page, const std::uint8_t *data);

bool clear();

// 水平スクロールの速度 (値が小さいほど更新間隔が短い = 速い。フレーム数で指定)
enum class ScrollSpeed : std::uint8_t {
    kFrames2 = 0x07,
    kFrames3 = 0x04,
    kFrames4 = 0x05,
    kFrames5 = 0x00,
    kFrames25 = 0x06,
    kFrames64 = 0x01,
    kFrames128 = 0x02,
    kFrames256 = 0x03,
};

enum class ScrollDirection : std::uint8_t {
    kRight = 0x26,
    kLeft = 0x27,
};

// 指定ページ範囲 (start_page〜end_page) の水平スクロールを開始する。
// ハードウェアスクロールのため MCU の負荷はない。
bool scroll(ScrollDirection dir, unsigned start_page = 0, unsigned end_page = kPages - 1,
            ScrollSpeed speed = ScrollSpeed::kFrames5);

// 左右スクロールの短縮形
bool scroll_left(unsigned start_page = 0, unsigned end_page = kPages - 1,
                 ScrollSpeed speed = ScrollSpeed::kFrames5);
bool scroll_right(unsigned start_page = 0, unsigned end_page = kPages - 1,
                  ScrollSpeed speed = ScrollSpeed::kFrames5);

// スクロールを停止する。停止後は表示 RAM の内容が不定になるため、write_page() で再描画すること。
bool stop_scroll();

}  // namespace chips::ssd1306
