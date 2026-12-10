#pragma once

#include <cstddef>
#include <cstdint>

// Winbond W25Q16JV (16Mbit SPI NOR、フォント用)。SPI1 を SD カードと共有、CS=PB2。
namespace init_chips::w25q16 {

// 命令
constexpr std::uint8_t kCmdReleasePowerDown = 0xAB;
constexpr std::uint8_t kCmdReadStatus1 = 0x05;
constexpr std::uint8_t kCmdJedecId = 0x9F;
constexpr std::uint8_t kCmdRead = 0x03;

// JEDEC ID
constexpr std::uint8_t kManufacturerWinbond = 0xEF;
constexpr std::uint8_t kMemoryTypeW25Q = 0x40;
constexpr std::uint8_t kCapacity16Mbit = 0x15;

// ステータスレジスタ 1
constexpr std::uint8_t kStatusBusy = 1u << 0;

constexpr std::uint32_t kPowerUpWaitMs = 1;  // tRES1 (3µs) 以上

struct JedecId {
    std::uint8_t manufacturer = 0;
    std::uint8_t memory_type = 0;
    std::uint8_t capacity = 0;
};

// SPI1 を初期化し、パワーダウン解除 → JEDEC ID を確認する。ID が違えば false。
bool init(JedecId *id = nullptr);

// 連続読み出し
void read(std::uint32_t addr, std::uint8_t *data, std::size_t len);

}  // namespace init_chips::w25q16
