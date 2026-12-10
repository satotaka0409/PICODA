#include "mcp4651.hpp"

namespace init_chips::mcp4651 {
namespace {

constexpr std::uint8_t kDataMsbMask = 0x03;  // データ bit9:8 (コマンドバイト bit1:0)

std::uint8_t command_byte(MemAddr addr, Command cmd, std::uint16_t data) {
    return static_cast<std::uint8_t>((addr << kMemAddrShift) | cmd | ((data >> 8) & kDataMsbMask));
}

}  // namespace

bool set_wiper(MemAddr wiper, std::uint16_t step) {
    if (step > kMaxStep) step = kMaxStep;
    const std::uint8_t buf[2] = {command_byte(wiper, kCmdWrite, step),
                                 static_cast<std::uint8_t>(step & 0xFF)};
    return i2c_write(kBus, kI2cAddr, buf, sizeof buf);
}

bool get_wiper(MemAddr wiper, std::uint16_t &step) {
    const std::uint8_t cmd = command_byte(wiper, kCmdRead, 0);
    std::uint8_t rx[2] = {};
    if (!i2c_write_read(kBus, kI2cAddr, &cmd, 1, rx, sizeof rx)) return false;
    step = static_cast<std::uint16_t>(((rx[0] & kDataMsbMask) << 8) | rx[1]);
    return true;
}

bool set_volume(std::uint16_t step) {
    return set_wiper(kWiper0, step) && set_wiper(kWiper1, step);
}

bool init() {
    i2c_init(kBus);
    if (!set_volume(kMuteStep)) return false;

    std::uint16_t w0 = 0xFFFF;
    std::uint16_t w1 = 0xFFFF;
    return get_wiper(kWiper0, w0) && get_wiper(kWiper1, w1) && w0 == kMuteStep && w1 == kMuteStep;
}

}  // namespace init_chips::mcp4651
