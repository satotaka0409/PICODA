#pragma once

#include "mmio.hpp"

namespace init_chips::pins {

// SPI1 共有バスの CS (10kΩ プルアップ付き。常に片方のみ Low にする)
constexpr hw::Port kSdCsPort = hw::kPortA;
constexpr unsigned kSdCsPin = 4;
constexpr hw::Port kFlashCsPort = hw::kPortB;
constexpr unsigned kFlashCsPin = 2;

// SD カード検出 (内蔵プルアップ入力)
constexpr hw::Port kSdDetPort = hw::kPortB;
constexpr unsigned kSdDetPin = 1;

// WS2812B データ (TIM1_CH1)
constexpr hw::Port kLedDataPort = hw::kPortA;
constexpr unsigned kLedDataPin = 8;

}  // namespace init_chips::pins
