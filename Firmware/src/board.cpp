#include "board.hpp"

#include <cerrno>
#include <cstddef>
#include <sys/types.h>

#include "io/mmio.hpp"

namespace {

using namespace io::hw;

io::Uart g_uart;  // stdio (_write / _read) と Board::uart() で共有する

constexpr std::uintptr_t kGpioOutDr = 0x0C;
constexpr Port kLedPortId = static_cast<Port>(board::kLedPort);

// SysTick (QingKe V4): CNTL を HCLK で自走カウントさせて時間計測に使う
constexpr std::uintptr_t kSysTick = 0xE000F000;
constexpr std::uintptr_t kStkCtlr = kSysTick + 0x00;
constexpr std::uintptr_t kStkCntl = kSysTick + 0x08;
constexpr std::uint32_t kStkEnableHclk = (1u << 0) | (1u << 2);

std::uint32_t g_millis_last = 0;  // SysTick の前回値
std::uint32_t g_millis_rem = 0;   // 1ms 未満の端数 (ティック)
std::uint32_t g_millis = 0;

}  // namespace

extern "C" {

extern char _end;
extern char _stack_bottom;

int _write(int, const char *buf, size_t len) {
    g_uart.write(reinterpret_cast<const std::uint8_t *>(buf), len);
    return static_cast<int>(len);
}

// 1 バイト受信するまで待ち、その 1 バイトを返す
int _read(int, char *buf, int len) {
    if (len <= 0) return 0;
    std::uint8_t byte = 0;
    g_uart.read_byte(byte);
    buf[0] = static_cast<char>(byte);
    return 1;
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

}  // extern "C"

namespace board {

void Board::init() {
    reg(kRccApb2Enr) |= kApb2Afio | kApb2IopC;

    g_uart.init(kUartBaud);

    gpio_config(kLedPortId, kLedPin, kGpioOutPp);
    led_set(false);

    reg(kStkCtlr) = kStkEnableHclk;
    g_millis_last = reg(kStkCntl);
}

std::uint32_t millis() {
    constexpr std::uint32_t kTicksPerMs = kSysClockHz / 1000;
    const std::uint32_t now = reg(kStkCntl);
    g_millis_rem += now - g_millis_last;
    g_millis_last = now;
    g_millis += g_millis_rem / kTicksPerMs;
    g_millis_rem %= kTicksPerMs;
    return g_millis;
}

void Board::led_set(bool on) {
    gpio_write(kLedPortId, kLedPin, on);
}

void Board::led_toggle() {
    reg(gpio_base(kLedPortId) + kGpioOutDr) ^= 1u << kLedPin;
}

io::Uart &Board::uart() {
    return g_uart;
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
