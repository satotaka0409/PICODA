#include "font.hpp"

#include <cstddef>

#include "../chips/w25q16.hpp"

namespace display::font {
namespace {

constexpr std::uint32_t kHeaderBytes = 32;
constexpr std::uint8_t kMagic[4] = {'A', '5', 'F', 'N'};
constexpr std::uint32_t kHalfBytes = 12;
constexpr std::uint32_t kFullBytes = 24;
constexpr std::uint32_t kAsciiFirst = 0x20;
constexpr std::uint32_t kAsciiLast = 0x7E;
constexpr std::uint32_t kKanaFirst = 0xFF61;
constexpr std::uint32_t kKanaLast = 0xFF9F;
constexpr std::uint32_t kKanaBase = kAsciiLast - kAsciiFirst + 1;  // 半角カナは ASCII の直後

struct Layout {
    bool valid = false;
    std::uint32_t index_off = 0;
    std::uint32_t index_count = 0;
    std::uint32_t full_off = 0;
};
Layout g_layout;

std::uint32_t le16(const std::uint8_t *p) { return p[0] | (p[1] << 8); }
std::uint32_t le32(const std::uint8_t *p) { return le16(p) | (le16(p + 2) << 16); }

// 成功したヘッダだけ覚える。失敗 (未書き込み) は毎回読み直すので、フォント書き込み後もすぐ使える
const Layout &layout() {
    if (g_layout.valid) return g_layout;
    std::uint8_t head[kHeaderBytes];
    chips::w25q16::read(0, head, sizeof head);
    for (unsigned i = 0; i < 4; ++i) {
        if (head[i] != kMagic[i]) return g_layout;
    }
    g_layout.index_off = le32(head + 14);
    g_layout.full_off = le32(head + 18);
    if (g_layout.full_off <= g_layout.index_off) return g_layout;
    g_layout.index_count = (g_layout.full_off - g_layout.index_off) / 4;
    g_layout.valid = true;
    return g_layout;
}

void unpack(const std::uint8_t *data, unsigned width, Glyph *g) {
    g->width = static_cast<std::uint8_t>(width);
    for (unsigned y = 0; y < kHeight; ++y) {
        g->rows[y] = width == kHalfWidth
                         ? static_cast<std::uint16_t>(data[y] << 8)
                         : static_cast<std::uint16_t>((data[2 * y] << 8) | data[2 * y + 1]);
    }
}

bool read_half(std::uint32_t slot, Glyph *g) {
    std::uint8_t data[kHalfBytes];
    chips::w25q16::read(kHeaderBytes + slot * kHalfBytes, data, sizeof data);
    unpack(data, kHalfWidth, g);
    return true;
}

// 索引表 ([Unicode u16, グリフ添字 u16]、Unicode 昇順) を二分探索する
bool read_full(std::uint32_t cp, const Layout &l, Glyph *g) {
    std::uint32_t lo = 0;
    std::uint32_t hi = l.index_count;
    while (lo < hi) {
        const std::uint32_t mid = (lo + hi) / 2;
        std::uint8_t entry[4];
        chips::w25q16::read(l.index_off + mid * 4, entry, sizeof entry);
        const std::uint32_t u = le16(entry);
        if (u == cp) {
            std::uint8_t data[kFullBytes];
            chips::w25q16::read(l.full_off + le16(entry + 2) * kFullBytes, data, sizeof data);
            unpack(data, kFullWidth, g);
            return true;
        }
        if (u < cp) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return false;
}

}  // namespace

const char *next_codepoint(const char *utf8, std::uint32_t *cp) {
    const auto *p = reinterpret_cast<const std::uint8_t *>(utf8);
    unsigned extra = 0;
    std::uint32_t v = 0;
    if (p[0] < 0x80) {
        *cp = p[0];
        return utf8 + 1;
    } else if ((p[0] & 0xE0) == 0xC0) {
        extra = 1;
        v = p[0] & 0x1F;
    } else if ((p[0] & 0xF0) == 0xE0) {
        extra = 2;
        v = p[0] & 0x0F;
    } else {
        *cp = '?';  // 4 バイト (BMP 外) と不正な先頭バイト
        return utf8 + 1;
    }
    for (unsigned i = 1; i <= extra; ++i) {
        if ((p[i] & 0xC0) != 0x80) {  // 途中で終わった。NUL も含めて、そのバイトは消費しない
            *cp = '?';
            return utf8 + i;
        }
        v = (v << 6) | (p[i] & 0x3F);
    }
    *cp = v;
    return utf8 + 1 + extra;
}

bool read_glyph(std::uint32_t cp, Glyph *glyph) {
    const Layout &l = layout();
    if (!l.valid) return false;
    if (cp >= kAsciiFirst && cp <= kAsciiLast) return read_half(cp - kAsciiFirst, glyph);
    if (cp >= kKanaFirst && cp <= kKanaLast) return read_half(kKanaBase + (cp - kKanaFirst), glyph);
    if (cp >= 0x80 && read_full(cp, l, glyph)) return true;
    return read_half('?' - kAsciiFirst, glyph);
}

}  // namespace display::font
