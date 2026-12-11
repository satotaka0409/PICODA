#pragma once

#include <cstdint>

#include "game_format.hpp"
#include "host_api.h"

// 外付け SPI Flash のゲームバンドルを読み、選んだゲームを RAM の固定番地へ読み込んで実行する。
// chips::w25q16 が初期化済みであること。Flash の読み出し中は SD カードにアクセスしないこと。
namespace game {

class GameBundle {
public:
    // ヘッダとゲーム表を読んで検査する。バンドルが無い・不正なら false (count() は 0)
    bool init();

    unsigned count() const { return count_; }
    const char *name(unsigned index) const { return index < count_ ? entries_[index].name : ""; }

    // index のゲームを RAM へ読み込み、CRC32 を検証する。成功なら entry にエントリ関数を返す
    bool load(unsigned index, GameEntryFn &entry);

    // load() して実行する。ゲームが戻した値を返す。読み込みに失敗したら -1
    int run(unsigned index, const GameHostApi &api);

private:
    GameEntry entries_[kMaxGames] = {};
    unsigned count_ = 0;
};

}  // namespace game
