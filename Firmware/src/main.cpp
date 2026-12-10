#include <cstdio>

#include "board.hpp"
#include "init_chips/init_chips.hpp"
#include "version.h"

int main() {
    board::init();
    std::printf("USB-Sounder FW %s (%s)\r\n", USB_SOUNDER_FW_VERSION, USB_SOUNDER_FW_GIT_HASH);

    const init_chips::Result r = init_chips::init_all();
    std::printf("init: mcp4651=%d tac5112=%d (sts0=%02X sts1=%02X) ssd1306=%d w25q16=%d (id=%02X %02X %02X)\r\n",
                r.mcp4651, r.tac5112, r.tac5112_status.dev_sts0, r.tac5112_status.dev_sts1,
                r.ssd1306, r.w25q16, r.flash_id.manufacturer, r.flash_id.memory_type,
                r.flash_id.capacity);
    std::printf("init: sd type=%d det=%d\r\n", static_cast<int>(r.sd.type), r.sd.card_present_pin);

    while (true) {
        board::led_toggle();
        board::delay_ms(500);
    }
}
