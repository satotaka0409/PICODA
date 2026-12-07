#include <cstdio>

#include "board.hpp"
#include "version.h"

int main() {
    board::init();
    std::printf("PICODA FW %s (%s)\n", PICODA_FW_VERSION, PICODA_FW_GIT_HASH);

    while (true) {
        board::led_toggle();
        sleep_ms(500);
    }
}
