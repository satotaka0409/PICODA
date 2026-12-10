#pragma once

#include <cstdint>

// WS2812B (動作モード表示 LED 1 個)。PA8 = TIM1_CH1 の PWM を DMA1 ch5 (TIM1_UP) で更新して送信する。
namespace init_chips::ws2812 {

// ビット時間は 800kHz (1.25µs)。"0" は High 約 0.4µs、"1" は High 約 0.8µs
constexpr std::uint32_t kBitRateHz = 800000;
constexpr std::uint32_t kDuty0Percent = 30;
constexpr std::uint32_t kDuty1Percent = 60;

constexpr unsigned kBitsPerLed = 24;     // GRB 各 8bit
constexpr unsigned kResetSlots = 48;     // Low 50µs 以上 (48 x 1.25µs = 60µs)
constexpr unsigned kLedCount = 1;

// 電源 (抵抗+ツェナー) の電流余裕のため、全色の最大輝度をここで制限する (0〜255)
constexpr std::uint8_t kMaxBrightness = 32;

// タイマ・DMA・ピンを初期化し、全 LED に (0,0,0) を送って消灯する
void init();

// 色を設定して送信する (各成分は kMaxBrightness に制限される)
void set_color(std::uint8_t r, std::uint8_t g, std::uint8_t b);

}  // namespace init_chips::ws2812
