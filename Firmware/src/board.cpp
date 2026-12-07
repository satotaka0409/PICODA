#include "board.hpp"

#include "hardware/gpio.h"

namespace board {

void init() {
    stdio_init_all();

    uart_init(kUart, kUartBaud);
    gpio_set_function(kUartTxPin, GPIO_FUNC_UART);
    gpio_set_function(kUartRxPin, GPIO_FUNC_UART);

    gpio_init(kLedPin);
    gpio_set_dir(kLedPin, GPIO_OUT);
    gpio_put(kLedPin, false);
}

void led_toggle() {
    gpio_xor_mask(1u << kLedPin);
}

}  // namespace board
