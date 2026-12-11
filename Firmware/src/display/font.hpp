#pragma once

#include <cstdint>

// 外付け SPI Flash のフォント領域 (JFドット東雲ゴシック12、構造は .cursor/rules/外付けFlash.mdc) から
// グリフを読む。フォント領域のヘッダが無い (未書き込み) ときはすべて失敗する。
namespace display::font {

constexpr unsigned kHeight = 12;
constexpr unsigned kHalfWidth = 6;
constexpr unsigned kFullWidth = 12;

struct Glyph {
    std::uint8_t width = 0;                // 6 (半角) または 12 (全角)
    std::uint16_t rows[kHeight] = {};      // 上の行から。bit15 が左端
};

// UTF-8 の先頭から 1 文字を取り出し、*cp に Unicode を入れて進めた位置を返す。
// 不正なバイト列と BMP 外の文字は '?' (U+003F) にして 1 バイト進める。
const char *next_codepoint(const char *utf8, std::uint32_t *cp);

// cp のグリフを読む。収録外の文字は半角の '?' にする。フォントが読めなければ false。
bool read_glyph(std::uint32_t cp, Glyph *glyph);

}  // namespace display::font
