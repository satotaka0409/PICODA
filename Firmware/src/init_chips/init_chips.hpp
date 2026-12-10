#pragma once

#include "mcp4651.hpp"
#include "sd_card.hpp"
#include "tac5112.hpp"
#include "w25q16.hpp"
#include "ws2812.hpp"

namespace init_chips {

struct Result {
    bool mcu = false;
    bool led = false;
    bool mcp4651 = false;
    bool tac5112 = false;
    bool ssd1306 = false;
    bool w25q16 = false;
    tac5112::Status tac5112_status;
    w25q16::JedecId flash_id;
    sd_card::Result sd;

    // SD カードは未挿入でも正常なので、全体の判定には含めない
    bool all_ok() const { return mcu && led && mcp4651 && tac5112 && ssd1306 && w25q16; }
};

// 全チップを初期化する。チップごとの失敗は Result に記録し、残りの初期化は続行する。
// 順序: MCU → LED (消灯) → MCP4651 (ミュート) → TAC5112 → OLED → SPI Flash → SD カード
Result init_all();

}  // namespace init_chips
