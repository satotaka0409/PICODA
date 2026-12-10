#include "w25q16.hpp"

#include <cstddef>

#include "../board.hpp"
#include "pins.hpp"
#include "spi1.hpp"

namespace init_chips::w25q16 {
namespace {

// SD の CS が High であることを保証してから Flash を選択する (同時 Low 禁止)
void select() {
    hw::gpio_write(pins::kSdCsPort, pins::kSdCsPin, true);
    hw::gpio_write(pins::kFlashCsPort, pins::kFlashCsPin, false);
}

void deselect() {
    hw::gpio_write(pins::kFlashCsPort, pins::kFlashCsPin, true);
}

}  // namespace

bool init(JedecId *id) {
    spi1_init(Spi1Clock::kPclkDiv16);

    select();
    spi1_transfer(kCmdReleasePowerDown);
    deselect();
    board::delay_ms(kPowerUpWaitMs);

    JedecId got;
    select();
    spi1_transfer(kCmdJedecId);
    got.manufacturer = spi1_transfer(0xFF);
    got.memory_type = spi1_transfer(0xFF);
    got.capacity = spi1_transfer(0xFF);
    deselect();

    if (id) *id = got;
    return got.manufacturer == kManufacturerWinbond && got.memory_type == kMemoryTypeW25Q &&
           got.capacity == kCapacity16Mbit;
}

void read(std::uint32_t addr, std::uint8_t *data, std::size_t len) {
    select();
    spi1_transfer(kCmdRead);
    spi1_transfer(static_cast<std::uint8_t>(addr >> 16));
    spi1_transfer(static_cast<std::uint8_t>(addr >> 8));
    spi1_transfer(static_cast<std::uint8_t>(addr));
    spi1_read(data, len);
    deselect();
}

}  // namespace init_chips::w25q16
