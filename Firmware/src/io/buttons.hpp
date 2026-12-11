#pragma once

#include <cstdint>

// タクトスイッチ 3 個 (PA0=MAIN / PA1=UP / PA2=DOWN。GND 接地 + 内蔵プルアップ) をポーリングで読む。
// update() を 5ms 程度の間隔で呼び続けること。戻り値のビットは game/host_api.h の GAME_BTN_* と同じ。
namespace io {

constexpr std::uint32_t kBtnUp = 0x01;
constexpr std::uint32_t kBtnDown = 0x02;
constexpr std::uint32_t kBtnMain = 0x04;

class Buttons {
public:
    static constexpr std::uint32_t kDebounceMs = 20;
    static constexpr std::uint32_t kLongPressMs = 1000;  // MAIN の長押し判定

    void init();

    // 状態を更新する (now_ms は board::millis())。以下のイベントは次の update() までの間だけ有効
    void update(std::uint32_t now_ms);

    std::uint32_t down() const { return stable_; }        // 押している間 1
    std::uint32_t pressed() const { return pressed_; }    // 押された瞬間
    std::uint32_t clicked() const { return clicked_; }    // MAIN が長押しにならずに離された瞬間
    bool long_pressed() const { return long_; }           // MAIN が kLongPressMs 押され続けた瞬間 (1 回だけ)

private:
    std::uint32_t read_raw() const;

    std::uint32_t stable_ = 0;
    std::uint32_t candidate_ = 0;
    std::uint32_t candidate_since_ = 0;
    std::uint32_t main_down_at_ = 0;
    std::uint32_t pressed_ = 0;
    std::uint32_t clicked_ = 0;
    bool long_ = false;
    bool long_fired_ = false;
};

}  // namespace io
