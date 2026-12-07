#pragma once

#include "hardware/uart.h"
#include "pico/stdlib.h"

namespace board {

// 仮割り当て（基板確定後に変更する）
inline uart_inst_t *const kUart = uart0;
constexpr uint kUartTxPin = 0;  // GP0 (DIP pin 1)
constexpr uint kUartRxPin = 1;  // GP1 (DIP pin 2)
constexpr uint kUartBaud = 115200;

constexpr uint kLedPin = PICO_DEFAULT_LED_PIN;

// クロック・UART(stdio)・LED を初期化する
void init();

void led_toggle();

}  // namespace board
