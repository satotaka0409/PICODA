#pragma once

namespace init_chips::ch32v305 {

// MCU 側の共通初期化: GPIO/AFIO クロック有効化と、SPI の CS ピンを非選択 (High) にする。
// 他のチップ初期化より先に呼ぶこと。
void init();

}  // namespace init_chips::ch32v305
