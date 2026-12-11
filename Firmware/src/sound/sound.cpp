#include "sound.hpp"

#include "../chips/mcp4651.hpp"

namespace sound {

bool Sound::init() {
    muted_ = true;
    volume_ = kDefaultVolume;
    // 先にミュートしておく (TAC5112 の起動中にノイズが出るのを防ぐ)
    if (!chips::mcp4651::init()) return false;
    awake_ = chips::tac5112::init(&status_);
    if (!awake_) return false;
    muted_ = false;
    return apply_volume();
}

bool Sound::sleep() {
    if (!awake_) return true;
    muted_ = true;
    if (!apply_volume()) return false;
    awake_ = !chips::tac5112::sleep();
    return !awake_;
}

bool Sound::wake() {
    if (awake_) return true;
    awake_ = chips::tac5112::init(&status_);
    if (!awake_) return false;
    muted_ = false;
    return apply_volume();
}

bool Sound::set_volume(std::uint8_t percent) {
    volume_ = percent > kMaxVolume ? kMaxVolume : percent;
    return apply_volume();
}

bool Sound::set_mute(bool on) {
    muted_ = on;
    return apply_volume();
}

bool Sound::apply_volume() {
    const std::uint16_t step = muted_ ? chips::mcp4651::kMuteStep
                                      : static_cast<std::uint16_t>(volume_ * chips::mcp4651::kMaxStep / kMaxVolume);
    return chips::mcp4651::set_volume(step);
}

}  // namespace sound
