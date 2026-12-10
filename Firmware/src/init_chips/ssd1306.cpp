#include "ssd1306.hpp"

#include <cstddef>

namespace init_chips::ssd1306 {
namespace {

constexpr std::size_t kChunk = 16;  // 1 回の転送で送るデータ数

bool commands(const std::uint8_t *cmds, std::size_t len) {
    std::uint8_t buf[32];
    if (len + 1 > sizeof buf) return false;
    buf[0] = kCtrlCommand;
    for (std::size_t i = 0; i < len; ++i) buf[i + 1] = cmds[i];
    return i2c_write(kBus, kI2cAddr, buf, len + 1);
}

bool set_page_position(unsigned page) {
    const std::uint8_t cmds[] = {static_cast<std::uint8_t>(kSetPageStart + page), kSetColLow,
                                 kSetColHigh};
    return commands(cmds, sizeof cmds);
}

}  // namespace

bool write_page(unsigned page, const std::uint8_t *data) {
    if (page >= kPages || !set_page_position(page)) return false;
    std::uint8_t buf[kChunk + 1];
    buf[0] = kCtrlData;
    for (unsigned x = 0; x < kWidth; x += kChunk) {
        for (std::size_t i = 0; i < kChunk; ++i) buf[i + 1] = data[x + i];
        if (!i2c_write(kBus, kI2cAddr, buf, sizeof buf)) return false;
    }
    return true;
}

bool clear() {
    static const std::uint8_t kBlank[kWidth] = {};
    for (unsigned page = 0; page < kPages; ++page) {
        if (!write_page(page, kBlank)) return false;
    }
    return true;
}

bool init() {
    i2c_init(kBus);

    const std::uint8_t cmds[] = {
        kDisplayOff,
        kSetClockDiv,      kClockDivDefault,
        kSetMultiplex,     kMultiplex64,
        kSetDisplayOffset, 0x00,
        kSetStartLine,
        kChargePump,       kChargePumpEnable,
        kSetMemoryMode,    kMemoryModePage,
        kSegRemapReverse,
        kComScanReverse,
        kSetComPins,       kComPinsAltNoRemap,
        kSetContrast,      kContrastDefault,
        kSetPrecharge,     kPrechargeDefault,
        kSetVcomh,         kVcomhDefault,
        kResumeFromRam,
        kNormalDisplay,
    };
    if (!commands(cmds, sizeof cmds)) return false;

    if (!clear()) return false;
    const std::uint8_t on[] = {kDisplayOn};
    return commands(on, sizeof on);
}

}  // namespace init_chips::ssd1306
