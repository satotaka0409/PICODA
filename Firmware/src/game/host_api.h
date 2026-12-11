#ifndef GAME_HOST_API_H
#define GAME_HOST_API_H

/* ゲーム (RAM に読み込んで実行するプログラム) と本体の間の ABI。
   ゲーム側のビルドからも include できるよう C で書く (-ffreestanding、libc なし)。
   ゲームのエントリは game_main(const GameHostApi *) で、終了要求が立ったら戻る。 */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GAME_HOST_API_VERSION 1

#define GAME_SCREEN_WIDTH 128
#define GAME_SCREEN_HEIGHT 64

/* buttons() の戻り値のビット (押している間 1) */
#define GAME_BTN_UP 0x01
#define GAME_BTN_DOWN 0x02
#define GAME_BTN_MAIN 0x04

typedef struct GameHostApi {
    uint32_t version; /* GAME_HOST_API_VERSION */
    uint32_t size;    /* この構造体のサイズ (将来の拡張で増える) */

    /* 描画: フレームバッファへ描き、present() で画面へ転送する */
    void (*clear)(void);
    void (*set_pixel)(int x, int y, int on);
    void (*fill_rect)(int x, int y, int w, int h, int on);
    void (*draw_text)(int x, int y, const char *utf8);
    void (*present)(void);

    /* 入力・時間 */
    uint32_t (*buttons)(void);
    uint32_t (*millis)(void);
    void (*delay_ms)(uint32_t ms);
    uint32_t (*random)(void);

    /* 効果音: ch (0〜2) の矩形波を freq_hz で ms ミリ秒鳴らす。freq_hz = 0 でその声を止める */
    void (*tone)(int ch, uint32_t freq_hz, uint32_t ms);

    /* 0 以外ならゲームを終了して game_main から戻ること (モードボタン長押し) */
    int (*should_exit)(void);
} GameHostApi;

typedef int (*GameEntryFn)(const GameHostApi *api);

#ifdef __cplusplus
}
#endif

#endif /* GAME_HOST_API_H */
