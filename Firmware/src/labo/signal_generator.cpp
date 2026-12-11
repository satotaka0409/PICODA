#include "signal_generator.hpp"

#include <array>

namespace labo {
namespace {

constexpr unsigned kQuarterSteps = 256;  // 1/4 周期の分割数
constexpr double kHalfPi = 1.57079632679489661923;

// テイラー展開による sin (0〜π/2 で使う)。テーブル生成専用でコンパイル時に評価するため、
// 実行時の double 演算は発生しない (Q23 の精度確保のため float にしない)
constexpr double taylor_sin(double x) {
    double term = x, sum = x;
    for (int n = 1; n <= 8; ++n) {
        term *= -x * x / ((2 * n) * (2 * n + 1));
        sum += term;
    }
    return sum;
}

// sin の 1/4 周期テーブル (Q23)。補間用に 257 点 (0〜π/2 を両端含む)
constexpr std::array<std::int32_t, kQuarterSteps + 1> make_sine_table() {
    std::array<std::int32_t, kQuarterSteps + 1> t{};
    for (unsigned i = 0; i <= kQuarterSteps; ++i) {
        const double v = taylor_sin(kHalfPi * i / kQuarterSteps) * SignalGenerator::kFullScale;
        t[i] = static_cast<std::int32_t>(v + 0.5);
    }
    return t;
}
constexpr auto kSineTable = make_sine_table();

// 位相 (2^32 = 1 周期) から正弦波 (Q23) を求める。1/4 周期テーブル + 線形補間
std::int32_t sine_q23(std::uint32_t phase) {
    const unsigned quadrant = phase >> 30;
    std::uint32_t x = phase & 0x3FFFFFFFu;
    if (quadrant & 1) x = 0x3FFFFFFFu - x;  // 第 2/4 象限は折り返す
    const unsigned i = x >> 22;
    const std::int64_t frac = (x >> 6) & 0xFFFF;
    const std::int32_t a = kSineTable[i];
    const std::int32_t b = kSineTable[i + 1];
    const std::int32_t v = a + static_cast<std::int32_t>(((static_cast<std::int64_t>(b) - a) * frac) >> 16);
    return quadrant & 2 ? -v : v;  // 後半周期は符号反転
}

// デューティー比 (0〜1000) を 32bit 位相のしきい値に変換する
std::uint32_t permille_to_threshold(std::uint32_t permille) {
    if (permille >= 1000) return 0xFFFFFFFFu;
    return static_cast<std::uint32_t>((static_cast<std::uint64_t>(permille) << 32) / 1000);
}

}  // namespace

SignalGenerator::SignalGenerator(std::uint32_t sample_rate_hz)
    : sample_rate_(sample_rate_hz), max_mhz_(sample_rate_hz / 2 * 1000) {
    set_frequency_hz(1000);
    reset();
}

void SignalGenerator::set_waveform(Waveform w) {
    waveform_ = w;
    reset();
}

void SignalGenerator::set_frequency_mhz(std::uint32_t millihertz) {
    if (millihertz > max_mhz_) millihertz = max_mhz_;
    phase_inc_ = static_cast<std::uint32_t>((static_cast<std::uint64_t>(millihertz) << 32) /
                                            (static_cast<std::uint64_t>(sample_rate_) * 1000));
}

void SignalGenerator::set_amplitude_permille(std::uint16_t permille) {
    if (permille > 1000) permille = 1000;
    amplitude_q15_ = static_cast<std::uint32_t>(permille) * 32768 / 1000;
}

void SignalGenerator::set_duty_permille(std::uint16_t permille) {
    duty_threshold_ = permille_to_threshold(permille);
}

void SignalGenerator::set_pwm(const PwmConfig &cfg) {
    pwm_ = cfg;
    if (pwm_.cycles < 2) pwm_.cycles = 2;
    if (pwm_.min_duty_permille > 1000) pwm_.min_duty_permille = 1000;
    if (pwm_.max_duty_permille > 1000) pwm_.max_duty_permille = 1000;
    reset();
}

void SignalGenerator::set_phase_offset_deg(std::uint16_t degrees) {
    phase_offset_ = static_cast<std::uint32_t>((static_cast<std::uint64_t>(degrees % 360) << 32) / 360);
}

void SignalGenerator::set_channel_enabled(Channel ch, bool enabled) {
    enabled_[static_cast<unsigned>(ch)] = enabled;
}

void SignalGenerator::reset() {
    phase_ = 0;
    noise_state_ = 0x12345678;
    for (unsigned ch = 0; ch < 2; ++ch) {
        prev_phase_[ch] = ch ? phase_offset_ : 0;
        pwm_cycle_[ch] = 0;
        update_pwm_duty(ch);
    }
}

// PWM の現在の周期番号から、そのチャンネルの矩形波のデューティーを更新する
void SignalGenerator::update_pwm_duty(unsigned ch) {
    const std::uint32_t idx = pwm_cycle_[ch] % pwm_.cycles;
    const std::int32_t span = static_cast<std::int32_t>(pwm_.max_duty_permille) - pwm_.min_duty_permille;
    const std::int32_t duty = pwm_.min_duty_permille + span * static_cast<std::int32_t>(idx) / (pwm_.cycles - 1);
    pwm_threshold_[ch] = permille_to_threshold(static_cast<std::uint32_t>(duty < 0 ? 0 : duty));
}

std::int32_t SignalGenerator::sample(Channel ch) {
    const unsigned c = static_cast<unsigned>(ch);
    if (!enabled_[c]) return 0;
    const std::uint32_t p = phase_ + (c ? phase_offset_ : 0);
    constexpr std::int32_t kF = kFullScale;
    std::int32_t v = 0;

    switch (waveform_) {
    case Waveform::kSilence:
        return 0;
    case Waveform::kSine:
        v = sine_q23(p);
        break;
    case Waveform::kSquare:
        v = p < duty_threshold_ ? kF : -kF;
        break;
    case Waveform::kTriangle: {
        // 位相を 1/4 周期ずらして 0 から立ち上がるようにし、前半は上昇・後半は下降させる
        const std::uint32_t q = p + 0x40000000u;
        const std::uint32_t folded = q < 0x80000000u ? q : ~q;
        v = static_cast<std::int32_t>(folded >> 7) - (1 << 23);
        break;
    }
    case Waveform::kSawtooth:
        v = static_cast<std::int32_t>(p >> 8) - (1 << 23);
        break;
    case Waveform::kPwm:
        if (p < prev_phase_[c]) {  // 位相が折り返したら次の矩形波へ
            ++pwm_cycle_[c];
            update_pwm_duty(c);
        }
        prev_phase_[c] = p;
        v = p < pwm_threshold_[c] ? kF : -kF;
        break;
    case Waveform::kNoise:
        // xorshift32。上位 24bit を符号付きで使う
        noise_state_ ^= noise_state_ << 13;
        noise_state_ ^= noise_state_ >> 17;
        noise_state_ ^= noise_state_ << 5;
        v = static_cast<std::int32_t>(noise_state_) >> 8;
        break;
    }
    return static_cast<std::int32_t>((static_cast<std::int64_t>(v) * amplitude_q15_) >> 15);
}

void SignalGenerator::render(std::int32_t *out, std::size_t frames) {
    for (std::size_t i = 0; i < frames; ++i) {
        out[2 * i] = sample(Channel::kLeft) * 256;       // 24bit を上位 32bit へ左詰め
        out[2 * i + 1] = sample(Channel::kRight) * 256;
        phase_ += phase_inc_;
    }
}

}  // namespace labo
