#include "ch32v305.hpp"

#include "pins.hpp"

namespace io::ch32v305 {

// 周辺チップで使う GPIO ポートのクロックを有効にし、SPI Flash / SD の CS を設定する
void init() {
    using namespace hw;
    reg(kRccApb2Enr) |= kApb2Afio | kApb2IopA | kApb2IopB | kApb2IopC;

    // CS を先に High にしてから出力にする (起動時の誤選択防止)
    gpio_write(pins::kSdCsPort, pins::kSdCsPin, true);
    gpio_write(pins::kFlashCsPort, pins::kFlashCsPin, true);
    gpio_config(pins::kSdCsPort, pins::kSdCsPin, kGpioOutPp);
    gpio_config(pins::kFlashCsPort, pins::kFlashCsPin, kGpioOutPp);
}

}  // namespace io::ch32v305
