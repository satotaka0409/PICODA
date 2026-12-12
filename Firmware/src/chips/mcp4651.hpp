#pragma once

#include <cstdint>

#include "../io/i2c_master.hpp"

// Microchip MCP4651 (2ch デジタルポテンショメータ 10kΩ、ヘッドホン音量用)。I2C1。
namespace chips::mcp4651 {

constexpr io::I2cBus kBus = io::I2cBus::kI2c1;
constexpr std::uint8_t kI2cAddr = 0x28;  // 0101 A2 A1 A0 (TSSOP-14、A2/A1/A0=GND)

// 内部メモリアドレス (コマンドバイトの bit7:4)
enum MemAddr : std::uint8_t {
    kWiper0 = 0x0,
    kWiper1 = 0x1,
};

// コマンド (コマンドバイトの bit3:2)
enum Command : std::uint8_t {
    kCmdWrite = 0x0 << 2,
    kCmdRead = 0x3 << 2,
};

constexpr unsigned kMemAddrShift = 4;
constexpr std::uint16_t kMaxStep = 0x100;  // 257 ステップ (0x000〜0x100)
constexpr std::uint16_t kMuteStep = 0x000;

// ワイパ値の書き込み (step: 0〜0x100)
bool set_wiper(MemAddr wiper, std::uint16_t step);

// ワイパ値の読み出し
bool get_wiper(MemAddr wiper, std::uint16_t &step);

// 両チャンネルを同じ値にする
bool set_volume(std::uint16_t step);

// 0 から step まで ms ミリ秒かけて上げる。変化した段だけ書く。
bool ramp_volume(std::uint16_t step, std::uint32_t ms);

// 電源投入直後はミッドスケール (0x80) で起動するため、最小音量 (ミュート) を書き込み、
// 読み戻して確認する。
bool init();

}  // namespace chips::mcp4651
