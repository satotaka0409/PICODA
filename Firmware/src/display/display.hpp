#pragma once

#include <cstdint>

#include "../chips/ssd1306.hpp"

// 表示装置の抽象化。OLED ドライバ (chips::ssd1306) の上位層で、
// フレームバッファに描画してから flush() で画面へ転送する。
namespace display {

constexpr unsigned kWidth = chips::ssd1306::kWidth;
constexpr unsigned kHeight = chips::ssd1306::kHeight;

class Display {
public:
    // OLED を初期化する。搭載品 (SSD1306 / SSD1309) を指定する。失敗時は false。
    bool init(chips::ssd1306::Driver driver = chips::ssd1306::Driver::kSsd1306);

    // --- フレームバッファの描画 (flush() するまで画面には反映されない) ---

    // フレームバッファを消去する (画面は flush() で消える)
    void clear();

    // 点を描く。on=false で消す。範囲外は無視する
    void set_pixel(int x, int y, bool on = true);

    void draw_hline(int x, int y, int width, bool on = true);
    void draw_vline(int x, int y, int height, bool on = true);

    // 矩形の枠 / 塗りつぶし
    void draw_rect(int x, int y, int width, int height, bool on = true);
    void fill_rect(int x, int y, int width, int height, bool on = true);

    // レベルメーター用の横棒。value は 0〜max で、左から value/max の長さを塗る
    void draw_bar(int x, int y, int width, int height, unsigned value, unsigned max);

    // 点を輝度つきで描く。0 は消す、255 は点灯、間は面積階調 (座標で決まる固定パターン)
    void plot_gray(int x, int y, std::uint8_t brightness);

    // 文字列 (UTF-8) を描く。x, y は左上で、1 文字は高さ 12 (半角 6 幅、全角 12 幅)。
    // brightness: 0 = 文字の部分を消す、255 = 全点灯、1〜254 = 面積階調 (SSD1306 は単色のため、
    // ドットの間引きで明るさを表す)。フォントは外付け Flash から読む。フォントが無ければ何も描かない
    void print_string(int x, int y, std::uint8_t brightness, const char *utf8);

    // 全点灯の print_string()
    void draw_text(int x, int y, const char *utf8);

    // 文字列の表示幅 (ピクセル)。フォントが無ければ 0
    unsigned text_width(const char *utf8) const;

    // フレームバッファを画面へ転送する。失敗時は false
    bool flush();

    // --- 画面全体の操作 ---

    // フレームバッファと画面の両方を消す。スクロールも停止する
    bool clear_screen();

    // ハードウェアスクロール (MCU の負荷なし)。指定ページ範囲 (8 行単位) が対象
    bool scroll_left(unsigned start_page = 0, unsigned end_page = chips::ssd1306::kPages - 1);
    bool scroll_right(unsigned start_page = 0, unsigned end_page = chips::ssd1306::kPages - 1);

    // スクロールを停止して、フレームバッファの内容を再描画する
    bool stop_scroll();

private:
    // 1 ページ (8 行) ごとに 128 列。bit0 が上、bit7 が下
    std::uint8_t buf_[chips::ssd1306::kPages][kWidth] = {};
};

}  // namespace display
