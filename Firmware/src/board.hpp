#pragma once

#include <cstdint>

#include "io/uart.hpp"

// 基板 (CH32V305CCT6 + 周辺回路) 全体の基本機能。クロック・UART(stdio)・LED・時間待ちをまとめる。
namespace board {

// 仮割り当て（基板確定後に変更する）
constexpr std::uint32_t kSysClockHz = 8'000'000;  // リセット直後の HSI
constexpr std::uint32_t kUartBaud = 115200;       // USART1: TX=PA9 / RX=PA10
constexpr unsigned kLedPort = 2;                  // 0=A, 1=B, 2=C
constexpr unsigned kLedPin = 1;                   // PC1 (CH32V305CCT6 に PC13 は無い。デバッグ用 LED/テストパッド)

// ミリ秒カウンタ (SysTick を積算する)。Board::init() の後に使い、約 500 秒より短い間隔で呼ぶこと
std::uint32_t millis();

// ミリ秒単位の待ち。Board::init() で SysTick を有効にした後に使うこと
void delay_ms(std::uint32_t ms);

class Board {
public:
    // クロック・UART(stdio)・LED・SysTick を初期化する。最初に 1 回だけ呼ぶ
    void init();

    // デバッグ用 LED
    void led_set(bool on);
    void led_toggle();

    // stdio (printf など) と共有している UART。直接の送受信にも使える
    io::Uart &uart();
};

}  // namespace board
