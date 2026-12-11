#pragma once

#include <cstddef>
#include <cstdint>

// SPI2 の I2S 機能による送信 (MCU → TAC5112 DIN)。PB12=WS(FSYNC) / PB13=CK(BCLK) / PB15=SD(DIN)。
// PB14 (DOUT、ADC 側) の受信は未対応。
// 形式は Philips I2S、32bit データ x 2ch (BCLK = 64 x fs)。
//
// ダブルバッファ: 内部に前半 (kFirst) / 後半 (kSecond) の 2 面を持ち、DMA1 ch5 がサーキュラで
// 順番に送信する。1 面を送り終えるたびに DMA 割り込み (ハーフ/コンプリート) が入り、
// 「書き換えてよい面」として記録される。アプリは別の面を送信中に poll() で面を受け取り、
// buffer() へサンプルを書いて commit() する。
//   使い方: init() → 両面を buffer()/commit() で埋める → start() → ループで poll()
//   kSlave : TAC5112 がコントローラ (tac5112::kControllerMode=true)。WS/CK は入力
//   kMaster: MCU が WS/CK を出力 (HCLK 分周のため 192kHz は誤差が出る。目安用)
namespace io {

enum class I2sRole : std::uint8_t { kSlave, kMaster };

class I2sOut {
public:
    enum class Half : std::uint8_t { kNone, kFirst, kSecond };

    static constexpr std::size_t kFramesPerHalf = 256;  // 1 面のフレーム数 (L/R 1 組 = 1 フレーム)
    static constexpr std::size_t kSamplesPerHalf = kFramesPerHalf * 2;

    // ピン・クロック・DMA 割り込みを設定する。両面は無音で初期化される。
    // sample_rate_hz は kMaster のときだけ使う。インスタンスは 1 つだけ作ること
    bool init(I2sRole role, std::uint32_t sample_rate_hz = 192000);

    bool start();  // 送信開始 (先頭は kFirst 面)
    void stop();
    bool running() const { return running_; }

    // 送り終えて書き換えてよい面を返す (なければ kNone)。呼ぶと通知は消える。
    // 割り込みで記録されるので、メインループのどこからでも呼べる
    Half poll();

    // 面の先頭 (L,R,L,R... の kSamplesPerHalf 個、24bit を上位に左詰めした 32bit)
    std::int32_t *buffer(Half h) { return buf_[h == Half::kSecond ? 1 : 0]; }

    // buffer() へ書き終えたら呼ぶ。I2S のデータレジスタは 16bit 幅で上位 → 下位の順に
    // 書く必要があるため、DMA 用に各サンプルの上下 16bit を入れ替える
    void commit(Half h);

    // 通知を取りこぼした (前の通知が未処理のまま次の通知が来た) 回数 = 書き込みが間に合わなかった回数
    std::uint32_t overruns() const { return overruns_; }

    // DMA 割り込みハンドラから呼ばれる (内部用)
    static void handle_irq();

    // 面の通知のたびに割り込みコンテキストから呼ばれるフック (メインループが止まっていても音を出し続けたい用途)。
    // フックの中で poll() / buffer() / commit() を使ってよい。nullptr で解除
    using IrqHook = void (*)(void *arg);
    void set_irq_hook(IrqHook hook, void *arg) {
        hook_arg_ = arg;
        hook_ = hook;
    }

private:
    IrqHook hook_ = nullptr;
    void *hook_arg_ = nullptr;
    alignas(4) std::int32_t buf_[2][kSamplesPerHalf] = {};
    volatile std::uint8_t pending_ = 0;  // bit0: 前半が空き、bit1: 後半が空き
    volatile std::uint32_t overruns_ = 0;
    bool running_ = false;
};

}  // namespace io
