#pragma once

#include <cstdint>

namespace board {

// 仮割り当て（基板確定後に変更する）
constexpr std::uint32_t kSysClockHz = 8'000'000;  // リセット直後の HSI
constexpr std::uint32_t kUartBaud = 115200;       // USART1: TX=PA9 / RX=PA10
constexpr unsigned kLedPort = 2;                  // 0=A, 1=B, 2=C
constexpr unsigned kLedPin = 1;                   // PC1 (CH32V305CCT6 に PC13 は無い。デバッグ用 LED/テストパッド)

// クロック・UART(stdio)・LED・SysTick を初期化する
void init();

void led_toggle();

void delay_ms(std::uint32_t ms);

}  // namespace board
