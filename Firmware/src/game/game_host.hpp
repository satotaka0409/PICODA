#pragma once

#include "../display/display.hpp"
#include "../io/buttons.hpp"
#include "../sound/tone_synth.hpp"
#include "host_api.h"

// ゲームへ渡す GameHostApi を、本体の Display / Buttons / ToneSynth につなぐ。
// ゲームのコールバックは C の関数ポインタなので、結線先は内部の静的変数に持つ (同時に使えるのは 1 組だけ)。
// ボタンの更新は、ゲームが呼ぶ buttons() / millis() / delay_ms() / should_exit() のたびに行う。
namespace game {

struct HostContext {
    display::Display *display;
    io::Buttons *buttons;
    sound::ToneSynth *synth;
};

// 結線して API 表を返す。終了要求は解除される
const GameHostApi &bind_host(const HostContext &ctx);

// ゲーム実行中にメインボタンの長押しがあったか (should_exit() が真になった理由)
bool exit_requested();

}  // namespace game
