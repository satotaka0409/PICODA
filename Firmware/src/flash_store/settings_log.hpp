#pragma once

#include <cstdint>

// 設定ログ。W25Q16 の 0x070000 から 64KB (フォント領域の末尾)。1 スロット 512 バイト。
// 形式は .cursor/rules/外付けFlash.mdc の「設定ログ」。
namespace flash_store {

constexpr std::uint32_t kSettingsBase = 0x070000;
constexpr std::uint32_t kSettingsBytes = 64u * 1024u;
constexpr unsigned kSettingsSlotBytes = 512;
constexpr unsigned kSettingsSlots = kSettingsBytes / kSettingsSlotBytes;  // 128
constexpr unsigned kTrackNameBytes = 122;
constexpr unsigned kGameSettingCount = 16;
constexpr unsigned kGameDataBytes = 20;
constexpr unsigned kGameRecordBytes = 24;  // ID 2 + CRC16 2 + データ 20

struct GameSetting {
    std::uint16_t id;
    std::uint8_t data[kGameDataBytes];
};

struct Settings {
    std::uint8_t volume;  // 0〜100
    std::uint16_t track_name_len;
    char track_name[kTrackNameBytes];  // UTF-8。有効長は track_name_len
    GameSetting game[kGameSettingCount];
};

// init_all で W25Q16 の初期化結果を渡す。false のときは読み書きしない。
void attach_settings(bool flash_ok);

// 最後に CRC が合ったスロット。無いときは volume を fallback にし、曲名とゲーム設定は空。
void load_settings(Settings &out, std::uint8_t volume_fallback);

// 内容が前回と同じなら書かない。空きが無ければ 64KB を消去して先頭から書く。
bool store_settings(const Settings &in);

// 音量だけ変える。曲名とゲーム設定は維持する。
std::uint8_t load_volume(std::uint8_t fallback);
bool store_volume(std::uint8_t percent);

// 再生曲のファイル名。122 バイトを超える分は UTF-8 の文字境界で切る。
bool store_track_name(const char *utf8, std::uint16_t len);

// index は 0〜15。CRC16 は ID と data から計算する。data は 20 バイト。
bool store_game_setting(std::uint8_t index, std::uint16_t game_id, const std::uint8_t data[kGameDataBytes]);

}  // namespace flash_store
