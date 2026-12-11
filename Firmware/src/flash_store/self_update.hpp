#pragma once

#include <cstdint>

#include "../file_sys/fat32.hpp"
#include "flash_store.hpp"

// 自分自身 (内蔵 Flash) のファームウェア更新。SD カードの FIRM.BIN (素のバイナリ、先頭 = 0x00000000) を使う。
// 実行中の内蔵 Flash を書き換えるため、次の 2 段階にする。
//   1. stage_from_sd: FIRM.BIN を検証し、外付け Flash の退避領域へ写す (この間に電源が切れても無害)
//   2. apply: RAM 上の関数が退避領域から内蔵 Flash へ書き込み、終わったらリセットする (戻らない)
namespace self_update {

constexpr const char *kFile = "FIRM.BIN";
constexpr std::uint32_t kStageBase = 0x0C0000;       // 外付け Flash の退避領域 (ゲーム領域の次)
constexpr std::uint32_t kMaxBytes = 256u * 1024u;    // 内蔵 Flash の容量
constexpr std::uint32_t kMinBytes = 256;

// fs はマウント済みであること。buf は flash_store::kChunkBytes 以上。成功時 size に FIRM.BIN の大きさを返す
flash_store::Result stage_from_sd(file_sys::Fat32 &fs, std::uint8_t *buf, std::uint32_t &size);

// 退避領域の size バイトを内蔵 Flash へ書いてリセットする。割り込みを禁止し、途中の電源断で起動不能になる
[[noreturn]] void apply(std::uint32_t size);

}  // namespace self_update
