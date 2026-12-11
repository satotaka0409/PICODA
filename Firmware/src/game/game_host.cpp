#include "game_host.hpp"

#include "../board.hpp"

namespace game {

namespace {

HostContext g_ctx{};
bool g_exit = false;
std::uint32_t g_rand = 2463534242u;

// ボタンを更新し、メインの長押しを終了要求として覚える
void poll() {
    g_ctx.buttons->update(board::millis());
    if (g_ctx.buttons->long_pressed()) g_exit = true;
}

void api_clear() { g_ctx.display->clear(); }
void api_set_pixel(int x, int y, int on) { g_ctx.display->set_pixel(x, y, on != 0); }
void api_fill_rect(int x, int y, int w, int h, int on) { g_ctx.display->fill_rect(x, y, w, h, on != 0); }
void api_draw_text(int x, int y, const char *s) { g_ctx.display->draw_text(x, y, s); }

void api_present() {
    g_ctx.display->flush();
    poll();
}

std::uint32_t api_buttons() {
    poll();
    return g_ctx.buttons->down();
}

std::uint32_t api_millis() { return board::millis(); }

void api_delay_ms(std::uint32_t ms) {
    const std::uint32_t start = board::millis();
    do {
        poll();
    } while (!g_exit && board::millis() - start < ms);
}

std::uint32_t api_random() {
    g_rand ^= g_rand << 13;  // xorshift32
    g_rand ^= g_rand >> 17;
    g_rand ^= g_rand << 5;
    return g_rand;
}

void api_tone(int ch, std::uint32_t freq_hz, std::uint32_t ms) {
    if (ch >= 0) g_ctx.synth->tone(static_cast<unsigned>(ch), freq_hz, ms);
}

int api_should_exit() {
    poll();
    return g_exit ? 1 : 0;
}

const GameHostApi kApi = {
    GAME_HOST_API_VERSION,
    sizeof(GameHostApi),
    api_clear,
    api_set_pixel,
    api_fill_rect,
    api_draw_text,
    api_present,
    api_buttons,
    api_millis,
    api_delay_ms,
    api_random,
    api_tone,
    api_should_exit,
};

}  // namespace

const GameHostApi &bind_host(const HostContext &ctx) {
    g_ctx = ctx;
    g_exit = false;
    g_rand ^= board::millis() | 1u;
    return kApi;
}

bool exit_requested() { return g_exit; }

}  // namespace game
