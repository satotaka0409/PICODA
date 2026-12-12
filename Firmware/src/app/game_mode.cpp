#include <cstdio>

#include "../board.hpp"
#include "../game/game_bundle.hpp"
#include "../game/game_host.hpp"
#include "../io/i2s_out.hpp"
#include "../sound/sound.hpp"
#include "../sound/tone_synth.hpp"
#include "../util/overlay.hpp"
#include "boot_request.hpp"
#include "modes.hpp"

namespace app {

namespace {

// .arena の先頭 16KB はゲームのロード先。その後ろに、ゲームモードの本体側オブジェクトを置く
struct GameModeMem {
    io::I2sOut i2s;
    sound::ToneSynth synth;
    sound::Sound snd;
    game::GameBundle bundle;
};
static_assert(game::kRamSize + sizeof(GameModeMem) <= util::kOverlayBytes, "ゲームモードのメモリが .arena に収まらない");

constexpr int kRowHeight = 12;
constexpr unsigned kVisibleRows = 4;

void draw_list(display::Display &d, const GameModeMem &m, unsigned selected) {
    d.clear();
    d.draw_text(0, 0, "GAME");
    if (m.bundle.count() == 0) {
        d.draw_text(0, 20, "NO GAME");
    } else {
        const unsigned first = selected >= kVisibleRows ? selected - kVisibleRows + 1 : 0;
        for (unsigned row = 0; row < kVisibleRows && first + row < m.bundle.count(); ++row) {
            const int y = 14 + static_cast<int>(row) * kRowHeight;
            if (first + row == selected) d.draw_text(0, y, ">");
            d.draw_text(8, y, m.bundle.name(first + row));
        }
    }
    d.flush();
}

}  // namespace

void run_game_mode(Env &env) {
    GameModeMem *m = util::overlay_new<GameModeMem>(game::kRamSize);

    // 音: TAC5212 を起こして I2S (スレーブ) を流し始める。失敗しても遊べる (無音)
    const bool sound_ok = m->snd.init() && m->i2s.init(io::I2sRole::kSlave);
    if (sound_ok) {
        m->synth.attach(m->i2s);
        m->i2s.start();
    } else {
        std::printf("game: sound init failed\r\n");
    }

    m->bundle.init();
    const game::HostContext ctx{&env.display, &env.buttons, &m->synth};

    unsigned selected = 0;
    while (true) {
        draw_list(env.display, *m, selected);

        // ゲーム選択: UP/DOWN で選び、メインのクリックで開始、長押しでモード選択へ
        bool start = false;
        while (!start) {
            env.buttons.update(board::millis());
            if (env.buttons.long_pressed()) reset_into(ModeId::kMenu);

            const unsigned n = m->bundle.count();
            const std::uint32_t p = env.buttons.pressed();
            if (n > 0 && (p & io::kBtnUp)) {
                selected = (selected + n - 1) % n;
                draw_list(env.display, *m, selected);
            } else if (n > 0 && (p & io::kBtnDown)) {
                selected = (selected + 1) % n;
                draw_list(env.display, *m, selected);
            }
            start = n > 0 && (env.buttons.clicked() & io::kBtnMain);
            board::delay_ms(5);
        }

        const int result = m->bundle.run(selected, game::bind_host(ctx));
        for (unsigned ch = 0; ch < sound::ToneSynth::kVoices; ++ch) m->synth.tone(ch, 0, 0);
        if (result < 0) {
            env.display.clear();
            env.display.draw_text(0, 0, "LOAD ERROR");
            env.display.flush();
            board::delay_ms(1500);
        }
    }
}

}  // namespace app
