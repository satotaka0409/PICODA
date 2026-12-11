#include "chips.hpp"

#include "../io/ch32v305.hpp"
#include "ssd1306.hpp"

namespace chips {

// 全チップを初期化する。順序は、GPIO (CS を先に High) → LED 消灯 → 音量ミュート →
// CODEC → 表示 → SPI Flash → SD。SPI1 は SD と Flash で共有するため最後にまとめる。
Result init_all() {
    Result r;
    io::ch32v305::init();
    r.mcu = true;
    ws2812::init();  // データ線のノイズで点灯しないよう早めに消灯を明示する
    r.led = true;
    r.mcp4651 = mcp4651::init();  // 音量 0 (ミュート) で起動する
    r.tac5112 = tac5112::init(&r.tac5112_status);
    r.ssd1306 = ssd1306::init();
    r.w25q16 = w25q16::init(&r.flash_id);
    r.sd = sd_card::init();  // 初期化後に SPI を高速化するため Flash の後に行う
    return r;
}

}  // namespace chips
