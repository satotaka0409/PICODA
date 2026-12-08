// UART に "HELLO WORLD" を出力しつつ LED を点滅させる動作確認用サンプル
#include <cstdio>

#include "board.hpp"

int main() {
    board::init();

    for (unsigned count = 0;; ++count) {
        std::printf("HELLO WORLD %u\r\n", count);
        board::led_toggle();
        board::delay_ms(500);
    }
}
