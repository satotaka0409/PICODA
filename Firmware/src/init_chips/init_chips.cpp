#include "init_chips.hpp"

#include "ch32v305.hpp"
#include "ssd1306.hpp"

namespace init_chips {

Result init_all() {
    Result r;
    ch32v305::init();
    r.mcu = true;
    ws2812::init();  // データ線のノイズで点灯しないよう早めに消灯を明示する
    r.led = true;
    r.mcp4651 = mcp4651::init();
    r.tac5112 = tac5112::init(&r.tac5112_status);
    r.ssd1306 = ssd1306::init();
    r.w25q16 = w25q16::init(&r.flash_id);
    r.sd = sd_card::init();
    return r;
}

}  // namespace init_chips
