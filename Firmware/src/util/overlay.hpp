#pragma once

#include <cstddef>
#include <cstdint>
#include <new>

extern "C" char _arena_start[];  // ld の .arena の先頭 (固定番地)

// 動作モードが排他で使う RAM 領域 (ld の .arena、40KB)。
// USB 用バッファ、デコーダの作業領域 (decode::Arena)、ゲームのロード先がここを共用する。
// モードを抜けるときはソフトウェアリセットし、次のモードが placement new で作り直す。
namespace util {

constexpr std::size_t kOverlayBytes = 40 * 1024;

inline std::uint8_t *overlay_base() {
    std::uint8_t *p = reinterpret_cast<std::uint8_t *>(_arena_start);
    asm("" : "+r"(p));  // 参照先の大きさをコンパイラに推測させない (-Warray-bounds 対策)
    return p;
}

// 領域の offset 番目のバイトに T を構築する。領域に収まることは呼び出し側の static_assert で確認する
template <typename T>
T *overlay_new(std::size_t offset) {
    return new (overlay_base() + offset) T();
}

}  // namespace util
