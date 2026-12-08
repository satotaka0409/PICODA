#include <cstdio>

#include "board.hpp"
#include "version.h"

int main() {
    board::init();
    std::printf("USB-Sounder FW %s (%s)\r\n", USB_SOUNDER_FW_VERSION, USB_SOUNDER_FW_GIT_HASH);

    while (true) {
        board::led_toggle();
        board::delay_ms(500);
    }
}
