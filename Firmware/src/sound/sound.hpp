#pragma once

#include <cstdint>

#include "../chips/tac5212.hpp"

// 音声出力の抽象クラス。CODEC (TAC5212) と電子ボリューム (MCP4651) をまとめて扱う。
// 呼び出し側はチップのレジスタを意識せず、電源・ミュート・音量だけを操作する。
// 前提: I2C1 は初期化済み (chips::init_all() 等)。I2S のデータ転送はこのクラスの範囲外。
namespace sound {

constexpr std::uint8_t kMaxVolume = 100;      // 音量は 0〜100 (%)
constexpr std::uint8_t kDefaultVolume = 30;   // 保存が無いときの音量
constexpr std::uint32_t kAnalogEnableDelayMs = 100;  // TAC5212 / MCP4651 初期化から ±9V EN まで
constexpr std::uint32_t kVolumeRampMs = 100;         // EN のあと、前回音量へ戻す時間

// 前回の音量 (0〜100%)。W25Q16 の設定ログを読む。無いときは kDefaultVolume
std::uint8_t saved_volume();

// 音量をログへ追記する。set_volume から呼ぶ
void remember_volume(std::uint8_t percent);

// percent を MCP4651 のワイパ値 (0〜0x100) にする
std::uint16_t volume_step(std::uint8_t percent);

class Sound {
public:
    // 音量 0 にしてから TAC5212 を初期化し、kVolumeRampMs かけて前回音量へ戻す。
    // ±9V の EN は chips::init_all() が先に行う。I2C が通らなければ false。
    bool init();

    // 低消費電力にする (ミュートしてから CODEC をスリープ)
    bool sleep();
    // スリープから復帰する (CODEC を再初期化し、音量を元に戻す)
    bool wake();

    // 音量 (0〜100 %)。範囲外は 100 に丸める。ミュート中は値だけ保持して出力は 0 のまま
    bool set_volume(std::uint8_t percent);
    std::uint8_t volume() const { return volume_; }

    // ミュート (ポップノイズ防止のため、再生開始/停止の前後で使う)
    bool set_mute(bool on);
    bool muted() const { return muted_; }

    bool awake() const { return awake_; }
    const chips::tac5212::Status &status() const { return status_; }

private:
    // 現在の音量 / ミュート状態を電子ボリュームへ反映する
    bool apply_volume();

    chips::tac5212::Status status_;
    std::uint8_t volume_ = kDefaultVolume;
    bool muted_ = true;
    bool awake_ = false;
};

}  // namespace sound
