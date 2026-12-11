#include "buttons.hpp"

#include <initializer_list>

#include "mmio.hpp"
#include "pins.hpp"

namespace io {

using namespace hw;

namespace {
constexpr std::uintptr_t kGpioIndr = 0x08;
}

void Buttons::init() {
    reg(kRccApb2Enr) |= kApb2IopA;
    for (const unsigned pin : {pins::kSwMainPin, pins::kSwUpPin, pins::kSwDownPin}) {
        gpio_config(pins::kSwPort, pin, kGpioInPull);
        gpio_write(pins::kSwPort, pin, true);  // ODR=1 でプルアップ
    }
}

std::uint32_t Buttons::read_raw() const {
    const std::uint32_t in = reg(gpio_base(pins::kSwPort) + kGpioIndr);
    std::uint32_t bits = 0;
    if (!(in & (1u << pins::kSwMainPin))) bits |= kBtnMain;
    if (!(in & (1u << pins::kSwUpPin))) bits |= kBtnUp;
    if (!(in & (1u << pins::kSwDownPin))) bits |= kBtnDown;
    return bits;
}

void Buttons::update(std::uint32_t now_ms) {
    pressed_ = 0;
    clicked_ = 0;
    long_ = false;

    const std::uint32_t raw = read_raw();
    if (raw != candidate_) {
        candidate_ = raw;
        candidate_since_ = now_ms;
    } else if (raw != stable_ && now_ms - candidate_since_ >= kDebounceMs) {
        pressed_ = raw & ~stable_;
        const std::uint32_t released = stable_ & ~raw;
        if ((released & kBtnMain) && !long_fired_) clicked_ = kBtnMain;
        if (pressed_ & kBtnMain) {
            main_down_at_ = now_ms;
            long_fired_ = false;
        }
        stable_ = raw;
    }

    if ((stable_ & kBtnMain) && !long_fired_ && now_ms - main_down_at_ >= kLongPressMs) {
        long_ = true;
        long_fired_ = true;
    }
}

}  // namespace io
