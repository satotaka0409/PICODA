#pragma once

#include <cstddef>

// デコーダ共通の作業領域 (ヒープを使わないための静的バンプアロケータ)。
// 同時に開けるデコーダは 1 つだけで、Decoder::open() の先頭で reset() される。
// 前の open() で確保した領域は無効になる。
namespace decode {

class Arena {
public:
    static constexpr std::size_t kBytes = 40 * 1024;  // FLAC 4096 サンプル x 2ch (約 36KB) が入る大きさ

    static void reset();
    static void *alloc(std::size_t bytes);  // 8 バイト境界。足りなければ nullptr
    static void *realloc(void *p, std::size_t bytes);
    static void free(void *p);  // 直近に確保した領域のときだけ回収する
};

}  // namespace decode
