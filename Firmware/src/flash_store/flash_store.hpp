#pragma once

#include <cstdint>

#include "../file_sys/fat32.hpp"

// 外付け SPI Flash (W25Q16) のフォント領域・ゲーム領域の検査と、SD カードのファイルからの書き込み。
// どちらの領域も先頭 32 バイトがヘッダで、末尾 4 バイトがヘッダ (先頭 28 バイト) の CRC32。
// 仕様は .cursor/rules/USB-Sounder.mdc の「フォント用 SPI Flash の管理」。
namespace flash_store {

constexpr std::uint32_t kHeaderBytes = 32;
constexpr std::uint32_t kChunkBytes = 4096;  // 書き込みに使う作業バッファ (Flash のセクタ 1 つ分)

struct Region {
    std::uint32_t base;       // Flash 上の先頭
    std::uint32_t size;       // 領域の大きさ
    std::uint8_t magic[4];
    std::uint8_t magic_len;
    std::uint8_t total_off;   // ヘッダ内の「全体サイズ (u32)」の位置
    std::uint8_t crc_off;     // ヘッダ内の「データ CRC32 (u32)」の位置 (データ = ヘッダの後ろ全部)
    const char *file;         // SD カードのルートの固定ファイル名
};

extern const Region kFont;  // 0x000000〜0x06FFFF、"A5FN"、FONT.BIN。0x070000〜は設定ログ
extern const Region kGame;  // 0x080000〜0x0BFFFF、"A5GM"、GAME.BIN

enum class Result : std::uint8_t {
    kOk,
    kNoCard,     // SD の読み出しに失敗した (カード無し / マウント不可)
    kNoFile,     // ファイルが無い
    kBadFile,    // ヘッダ不正 / サイズ超過 / CRC 不一致
    kFlashFail,  // Flash の消去 / 書き込み / ベリファイに失敗した
};

// Flash 上にヘッダ (マジックとヘッダ CRC32) が正しく書かれているか
bool present(const Region &region);

// region.file を読んで検証し、Flash の領域へ書き込む (消去 → 書き込み → ベリファイ → ヘッダの順)。
// fs はマウント済みであること。buf は kChunkBytes 以上
Result write_from_sd(const Region &region, file_sys::Fat32 &fs, std::uint8_t *buf);

// 領域の先頭セクタ (ヘッダ) を消して、未書き込み扱いにする。失敗で false
bool erase_header(const Region &region);

}  // namespace flash_store
