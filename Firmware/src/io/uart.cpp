#include "uart.hpp"

#include "../board.hpp"
#include "mmio.hpp"

namespace io {
namespace {

using namespace hw;

constexpr std::uintptr_t kUsart1 = 0x40013800;
constexpr std::uintptr_t kStatr = kUsart1 + 0x00;
constexpr std::uintptr_t kDatar = kUsart1 + 0x04;
constexpr std::uintptr_t kBrr = kUsart1 + 0x08;
constexpr std::uintptr_t kCtlr1 = kUsart1 + 0x0C;

// STATR
constexpr std::uint32_t kStatrPe = 1u << 0;
constexpr std::uint32_t kStatrFe = 1u << 1;
constexpr std::uint32_t kStatrNe = 1u << 2;
constexpr std::uint32_t kStatrOre = 1u << 3;
constexpr std::uint32_t kStatrRxne = 1u << 5;
constexpr std::uint32_t kStatrTc = 1u << 6;
constexpr std::uint32_t kStatrTxe = 1u << 7;
constexpr std::uint32_t kStatrErrors = kStatrPe | kStatrFe | kStatrNe | kStatrOre;

// CTLR1
constexpr std::uint32_t kCtlr1Re = 1u << 2;
constexpr std::uint32_t kCtlr1Te = 1u << 3;
constexpr std::uint32_t kCtlr1Ue = 1u << 13;

constexpr unsigned kTxPin = 9;
constexpr unsigned kRxPin = 10;

}  // namespace

void Uart::init(std::uint32_t baud) {
    reg(kRccApb2Enr) |= kApb2Afio | kApb2IopA | kApb2Usart1;
    gpio_config(kPortA, kTxPin, kGpioAfPp);
    gpio_config(kPortA, kRxPin, kGpioInFloat);

    reg(kBrr) = (board::kSysClockHz + baud / 2) / baud;
    reg(kCtlr1) = kCtlr1Ue | kCtlr1Te | kCtlr1Re;
}

void Uart::write_byte(std::uint8_t byte) {
    while (!(reg(kStatr) & kStatrTxe)) {
    }
    reg(kDatar) = byte;
}

void Uart::write(const std::uint8_t *data, std::size_t len) {
    for (std::size_t i = 0; i < len; ++i) write_byte(data[i]);
    while (!(reg(kStatr) & kStatrTc)) {
    }
}

void Uart::write_string(const char *str) {
    if (!str) return;
    while (*str) write_byte(static_cast<std::uint8_t>(*str++));
    while (!(reg(kStatr) & kStatrTc)) {
    }
}

bool Uart::available() const {
    return reg(kStatr) & kStatrRxne;
}

bool Uart::try_read(std::uint8_t &byte) {
    if (!available()) return false;
    byte = static_cast<std::uint8_t>(reg(kDatar));
    return true;
}

bool Uart::read_byte(std::uint8_t &byte, std::uint32_t timeout_ms) {
    if (try_read(byte)) return true;
    // 1ms 単位で待つ。timeout_ms=0 は無期限
    for (std::uint32_t t = 0; timeout_ms == 0 || t < timeout_ms; ++t) {
        board::delay_ms(1);
        if (try_read(byte)) return true;
    }
    return false;
}

std::size_t Uart::read(std::uint8_t *data, std::size_t len, std::uint32_t timeout_ms) {
    std::size_t n = 0;
    while (n < len && read_byte(data[n], timeout_ms)) ++n;
    return n;
}

bool Uart::take_error() {
    const std::uint32_t sts = reg(kStatr);
    if (!(sts & kStatrErrors)) return false;
    // STATR の読み出し後に DATAR を読むとエラーフラグがクリアされる。
    // 受信待ちのデータは失われる。
    const std::uint32_t discard = reg(kDatar);
    static_cast<void>(discard);
    return true;
}

}  // namespace io
