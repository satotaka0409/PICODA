#pragma once

#include "mmio.hpp"

namespace io::pins {

// SPI1 共有バスの CS (10kΩ プルアップ付き。常に片方のみ Low にする)
constexpr hw::Port kSdCsPort = hw::kPortA;
constexpr unsigned kSdCsPin = 4;
constexpr hw::Port kFlashCsPort = hw::kPortB;
constexpr unsigned kFlashCsPin = 2;

// WS2812B データ (TIM1_CH1)
constexpr hw::Port kLedDataPort = hw::kPortA;
constexpr unsigned kLedDataPin = 8;

// タクトスイッチ (GND 接地、内蔵プルアップ)
constexpr hw::Port kSwPort = hw::kPortA;
constexpr unsigned kSwMainPin = 0;
constexpr unsigned kSwUpPin = 1;
constexpr unsigned kSwDownPin = 2;

}  // namespace io::pins
