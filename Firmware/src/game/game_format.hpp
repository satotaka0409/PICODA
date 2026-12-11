#pragma once

#include <cstdint>

// ゲームバンドル (GAME.BIN / 外付け SPI Flash のゲーム領域) の形式。数値はリトルエンディアン。
// 仕様は .cursor/rules/USB-Sounder.mdc の「ゲーム」の節。
namespace game {

constexpr std::uint32_t kFlashBase = 0x080000;  // 外付け SPI Flash 上のゲーム領域
constexpr std::uint32_t kFlashSize = 0x040000;  // 256KB

constexpr std::uint32_t kRamBase = 0x20005800;  // ゲームの固定ロード番地 (ld の .arena の先頭と一致させる)
constexpr std::uint32_t kRamSize = 16 * 1024;

constexpr std::uint16_t kFormatVersion = 1;
constexpr unsigned kMaxGames = 16;
constexpr unsigned kNameBytes = 24;
constexpr std::uint8_t kMagic[4] = {'A', '5', 'G', 'M'};

struct BundleHeader {
    std::uint8_t magic[4];
    std::uint16_t version;
    std::uint16_t count;
    std::uint32_t total_size;   // ヘッダを含む全体のサイズ
    std::uint32_t data_crc32;   // ヘッダの後ろ (total_size - 32 バイト) の CRC32
    std::uint8_t reserved[12];
    std::uint32_t header_crc32; // 先頭 28 バイトの CRC32
};
static_assert(sizeof(BundleHeader) == 32, "ヘッダは 32 バイト");

struct GameEntry {
    char name[kNameBytes];        // UTF-8、NUL 終端
    std::uint32_t offset;         // イメージのバンドル先頭からのオフセット
    std::uint32_t size;           // イメージのサイズ
    std::uint32_t load_addr;      // ロード番地 (kRamBase と一致すること)
    std::uint32_t entry_offset;   // エントリのイメージ先頭からのオフセット
    std::uint32_t bss_size;       // イメージの後ろをゼロ埋めするサイズ
    std::uint32_t image_crc32;    // イメージの CRC32
};
static_assert(sizeof(GameEntry) == 48, "ゲーム表の 1 件は 48 バイト");

}  // namespace game
