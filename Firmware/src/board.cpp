#include "board.hpp"

#include <cerrno>
#include <cstddef>
#include <sys/types.h>

namespace {

inline volatile std::uint32_t &reg(std::uintptr_t addr) {
    return *reinterpret_cast<volatile std::uint32_t *>(addr);
}

constexpr std::uintptr_t kRcc = 0x40021000;
constexpr std::uintptr_t kRccApb2Enr = kRcc + 0x18;
constexpr std::uint32_t kApb2Afio = 1u << 0;
constexpr std::uint32_t kApb2IopA = 1u << 2;
constexpr std::uint32_t kApb2IopC = 1u << 4;
constexpr std::uint32_t kApb2Usart1 = 1u << 14;

constexpr std::uintptr_t gpio_base(unsigned port) {
    return 0x40010800 + port * 0x400;
}
constexpr std::uintptr_t kGpioCfgLr = 0x00;
constexpr std::uintptr_t kGpioCfgHr = 0x04;
constexpr std::uintptr_t kGpioOutDr = 0x0C;
constexpr std::uintptr_t kGpioBshr = 0x10;

// 4bit 設定: 0x3=Output PP 50MHz, 0xB=AF PP 50MHz, 0x4=Floating input
void gpio_config(unsigned port, unsigned pin, std::uint32_t cfg) {
    const std::uintptr_t addr = gpio_base(port) + (pin < 8 ? kGpioCfgLr : kGpioCfgHr);
    const unsigned shift = (pin & 7u) * 4;
    reg(addr) = (reg(addr) & ~(0xFu << shift)) | (cfg << shift);
}

constexpr std::uintptr_t kUsart1 = 0x40013800;
constexpr std::uintptr_t kUsartStatr = kUsart1 + 0x00;
constexpr std::uintptr_t kUsartDatar = kUsart1 + 0x04;
constexpr std::uintptr_t kUsartBrr = kUsart1 + 0x08;
constexpr std::uintptr_t kUsartCtlr1 = kUsart1 + 0x0C;
constexpr std::uint32_t kUsartTxe = 1u << 7;

// SysTick (QingKe V4): CNTL を HCLK で自走カウントさせて時間計測に使う
constexpr std::uintptr_t kSysTick = 0xE000F000;
constexpr std::uintptr_t kStkCtlr = kSysTick + 0x00;
constexpr std::uintptr_t kStkCntl = kSysTick + 0x08;
constexpr std::uint32_t kStkEnableHclk = (1u << 0) | (1u << 2);

}  // namespace

extern "C" {

extern char _end;
extern char _stack_bottom;

int _write(int, const char *buf, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        while (!(reg(kUsartStatr) & kUsartTxe)) {
        }
        reg(kUsartDatar) = static_cast<std::uint8_t>(buf[i]);
    }
    return static_cast<int>(len);
}

void *_sbrk(ptrdiff_t incr) {
    static char *brk = &_end;
    if (brk + incr > &_stack_bottom) {
        errno = ENOMEM;
        return reinterpret_cast<void *>(-1);
    }
    char *prev = brk;
    brk += incr;
    return prev;
}

// 以下は newlib が要求する未使用シスコールのスタブ
int _close(int) { return -1; }
int _fstat(int, void *) { return -1; }
int _isatty(int) { return 1; }
int _lseek(int, int, int) { return 0; }
int _read(int, char *, int) { return 0; }

}  // extern "C"

namespace board {

void init() {
    reg(kRccApb2Enr) |= kApb2Afio | kApb2IopA | kApb2IopC | kApb2Usart1;

    gpio_config(0, 9, 0xB);   // PA9  USART1_TX
    gpio_config(0, 10, 0x4);  // PA10 USART1_RX
    reg(kUsartBrr) = (kSysClockHz + kUartBaud / 2) / kUartBaud;
    reg(kUsartCtlr1) = (1u << 13) | (1u << 3) | (1u << 2);  // UE | TE | RE

    gpio_config(kLedPort, kLedPin, 0x3);
    reg(gpio_base(kLedPort) + kGpioBshr) = 1u << (kLedPin + 16);

    reg(kStkCtlr) = kStkEnableHclk;
}

void led_toggle() {
    reg(gpio_base(kLedPort) + kGpioOutDr) ^= 1u << kLedPin;
}

void delay_ms(std::uint32_t ms) {
    constexpr std::uint32_t kTicksPerMs = kSysClockHz / 1000;
    for (; ms > 0; --ms) {
        const std::uint32_t start = reg(kStkCntl);
        while (reg(kStkCntl) - start < kTicksPerMs) {
        }
    }
}

}  // namespace board
