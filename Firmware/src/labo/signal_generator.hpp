#pragma once

#include <cstddef>
#include <cstdint>

// 測定器モード用の信号発生器。波形をサンプル列として生成するだけで、出力先 (I2S/DMA) は持たない。
// 整数演算のみ (FPU 不要)。位相は 32bit アキュムレータ (2^32 = 1 周期)。
// 元仕様: USB-Sounder.mdc の「測定器モード」(矩形波・三角波・PWM、左右の位相ずらし)。
namespace labo {

enum class Waveform : std::uint8_t {
    kSilence,
    kSine,
    kSquare,    // デューティー比は set_duty_permille()
    kTriangle,
    kSawtooth,  // 立ち上がりのこぎり波
    kPwm,       // 矩形波のデューティー比を周期ごとに変えながら出し続ける
    kNoise,     // ホワイトノイズ
};

enum class Channel : std::uint8_t { kLeft = 0, kRight = 1 };

// PWM 波形の設定: 1 周期 (cycles 個の矩形波) の間に、デューティーを min から max へ直線的に変える
struct PwmConfig {
    std::uint16_t cycles = 10;                 // 1 周期あたりの矩形波の数 (2 以上)
    std::uint16_t min_duty_permille = 100;     // 最小デューティー比 (0.1%単位、0〜1000)
    std::uint16_t max_duty_permille = 900;     // 最大デューティー比
};

class SignalGenerator {
public:
    static constexpr std::uint32_t kDefaultSampleRate = 192000;
    static constexpr std::int32_t kFullScale = (1 << 23) - 1;  // 24bit の最大値

    explicit SignalGenerator(std::uint32_t sample_rate_hz = kDefaultSampleRate);

    void set_waveform(Waveform w);
    // 周波数。ナイキスト (サンプルレートの半分) を超える値は丸める
    void set_frequency_mhz(std::uint32_t millihertz);
    void set_frequency_hz(std::uint32_t hz) { set_frequency_mhz(hz * 1000u); }
    // 振幅 (0〜1000 = 0〜フルスケール)
    void set_amplitude_permille(std::uint16_t permille);
    // 矩形波のデューティー比 (0〜1000)
    void set_duty_permille(std::uint16_t permille);
    void set_pwm(const PwmConfig &cfg);
    // 右チャンネルの位相を左に対してずらす (度、0〜359)
    void set_phase_offset_deg(std::uint16_t degrees);
    void set_channel_enabled(Channel ch, bool enabled);

    // 位相と PWM の状態を先頭に戻す
    void reset();

    // L/R 交互の frames 組を生成する。1 サンプルは 24bit を 32bit の上位に左詰め (TAC5112 の WLEN=32 向け)
    void render(std::int32_t *out, std::size_t frames);

private:
    std::int32_t sample(Channel ch);
    void update_pwm_duty(unsigned ch);

    std::uint32_t sample_rate_;
    Waveform waveform_ = Waveform::kSine;
    std::uint32_t phase_inc_ = 0;
    std::uint32_t max_mhz_;
    std::uint32_t amplitude_q15_ = 32768 / 2;  // 既定は -6dBFS
    std::uint32_t duty_threshold_ = 0x80000000u;
    PwmConfig pwm_;
    std::uint32_t phase_offset_ = 0;
    bool enabled_[2] = {true, true};

    std::uint32_t phase_ = 0;
    std::uint32_t prev_phase_[2] = {0, 0};  // 周期の折り返し検出用
    std::uint32_t pwm_cycle_[2] = {0, 0};
    std::uint32_t pwm_threshold_[2] = {0, 0};
    std::uint32_t noise_state_ = 0x12345678;
};

}  // namespace labo
