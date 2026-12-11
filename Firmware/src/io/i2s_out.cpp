#include "i2s_out.hpp"

#include "../board.hpp"
#include "mmio.hpp"

namespace io {
namespace {

using namespace hw;

// SPI2 (I2S2)
constexpr std::uintptr_t kSpi2Base = 0x40003800;
constexpr std::uintptr_t kCtlr2 = kSpi2Base + 0x04;
constexpr std::uintptr_t kDatar = kSpi2Base + 0x0C;
constexpr std::uintptr_t kI2sCfgr = kSpi2Base + 0x1C;
constexpr std::uintptr_t kI2sPr = kSpi2Base + 0x20;

constexpr std::uint32_t kApb1Spi2 = 1u << 14;
constexpr std::uint32_t kCtlr2TxDmaEn = 1u << 1;

// I2SCFGR
constexpr std::uint32_t kChLen32 = 1u << 0;
constexpr std::uint32_t kDatLen32 = 2u << 1;
constexpr std::uint32_t kI2sStdPhilips = 0u << 4;
constexpr std::uint32_t kCfgSlaveTx = 0u << 8;
constexpr std::uint32_t kCfgMasterTx = 2u << 8;
constexpr std::uint32_t kI2sEn = 1u << 10;
constexpr std::uint32_t kI2sMod = 1u << 11;  // 1 = I2S モード

// I2SPR
constexpr std::uint32_t kOdd = 1u << 8;

// DMA1 チャネル 5 (SPI2_TX)
constexpr std::uintptr_t kDma1 = 0x40020000;
constexpr std::uintptr_t kDmaIntfr = kDma1 + 0x00;
constexpr std::uintptr_t kDmaIntfcr = kDma1 + 0x04;
constexpr std::uintptr_t kDmaCh = kDma1 + 0x08 + 0x14 * 4;
constexpr std::uintptr_t kDmaCfgr = kDmaCh + 0x00;
constexpr std::uintptr_t kDmaCntr = kDmaCh + 0x04;
constexpr std::uintptr_t kDmaPaddr = kDmaCh + 0x08;
constexpr std::uintptr_t kDmaMaddr = kDmaCh + 0x0C;

constexpr std::uint32_t kDmaEn = 1u << 0;
constexpr std::uint32_t kDmaTcie = 1u << 1;
constexpr std::uint32_t kDmaHtie = 1u << 2;
constexpr std::uint32_t kDmaDirMemToPer = 1u << 4;
constexpr std::uint32_t kDmaCirc = 1u << 5;
constexpr std::uint32_t kDmaMinc = 1u << 7;
constexpr std::uint32_t kDmaPsize16 = 1u << 8;
constexpr std::uint32_t kDmaMsize16 = 1u << 10;
constexpr std::uint32_t kDmaPrioHigh = 2u << 12;

// ch5 の割り込みフラグ (INTFR / INTFCR のビット 16〜19)
constexpr std::uint32_t kFlagAll = 0xFu << 16;
constexpr std::uint32_t kFlagTc = 1u << 17;
constexpr std::uint32_t kFlagHt = 1u << 18;

// PFIC (割り込みコントローラ): IENR1 は IRQ 0〜31 の許可ビット。DMA1_Channel5 は IRQ 31
constexpr std::uintptr_t kPficIenr1 = 0xE000E100;
constexpr unsigned kIrqDma1Ch5 = 31;

I2sOut *g_instance = nullptr;  // 割り込みハンドラから参照する唯一のインスタンス

// mstatus.MIE (グローバル割り込み許可) を落として元の値を返す / 戻す
inline std::uint32_t irq_disable() {
    std::uint32_t prev;
    asm volatile("csrrci %0, mstatus, 8" : "=r"(prev)::"memory");
    return prev;
}
inline void irq_restore(std::uint32_t prev) {
    if (prev & 8) asm volatile("csrsi mstatus, 8" ::: "memory");
}

}  // namespace

bool I2sOut::init(I2sRole role, std::uint32_t sample_rate_hz) {
    g_instance = this;
    for (auto &half : buf_) {
        for (auto &s : half) s = 0;
    }
    pending_ = 0;
    overruns_ = 0;
    running_ = false;

    reg(kRccApb2Enr) |= kApb2Afio | kApb2IopB;
    reg(kRccApb1Enr) |= kApb1Spi2;
    reg(kRccAhbEnr) |= kAhbDma1;

    // スレーブでは WS/CK は入力、マスタでは出力。SD (PB15) は常に出力
    const std::uint32_t clk_cfg = role == I2sRole::kSlave ? kGpioInFloat : kGpioAfPp;
    gpio_config(kPortB, 12, clk_cfg);
    gpio_config(kPortB, 13, clk_cfg);
    gpio_config(kPortB, 15, kGpioAfPp);

    reg(kI2sCfgr) = 0;
    reg(kCtlr2) = 0;

    if (role == I2sRole::kMaster) {
        // fs = I2SCLK / (64 x (2 x DIV + ODD))。MCK は出力しない
        if (sample_rate_hz == 0) return false;
        const std::uint32_t total = (board::kSysClockHz + 32u * sample_rate_hz) / (64u * sample_rate_hz);
        if (total < 4 || total > 2 * 255 + 1) return false;
        reg(kI2sPr) = (total >> 1) | ((total & 1) ? kOdd : 0);
    } else {
        reg(kI2sPr) = 2;  // スレーブでは使われない (既定値)
    }

    reg(kI2sCfgr) = kI2sMod | kChLen32 | kDatLen32 | kI2sStdPhilips |
                    (role == I2sRole::kSlave ? kCfgSlaveTx : kCfgMasterTx);
    reg(kPficIenr1) = 1u << kIrqDma1Ch5;  // DMA 割り込みを許可 (IENR は 1 を書いたビットだけ有効化される)
    return true;
}

bool I2sOut::start() {
    if (running_) return false;

    pending_ = 0;
    reg(kDmaCfgr) = 0;
    reg(kDmaIntfcr) = kFlagAll;
    reg(kDmaPaddr) = kDatar;
    reg(kDmaMaddr) = reinterpret_cast<std::uintptr_t>(buf_);
    reg(kDmaCntr) = static_cast<std::uint32_t>(2 * kSamplesPerHalf * 2);  // 16bit 転送: 1 サンプル = 2 回
    reg(kDmaCfgr) = kDmaDirMemToPer | kDmaCirc | kDmaMinc | kDmaPsize16 | kDmaMsize16 | kDmaPrioHigh |
                    kDmaTcie | kDmaHtie;
    reg(kDmaCfgr) |= kDmaEn;

    reg(kCtlr2) |= kCtlr2TxDmaEn;
    reg(kI2sCfgr) |= kI2sEn;
    running_ = true;
    return true;
}

void I2sOut::stop() {
    reg(kI2sCfgr) &= ~kI2sEn;
    reg(kCtlr2) &= ~kCtlr2TxDmaEn;
    reg(kDmaCfgr) &= ~(kDmaEn | kDmaTcie | kDmaHtie);
    reg(kDmaIntfcr) = kFlagAll;
    running_ = false;
}

I2sOut::Half I2sOut::poll() {
    // pending_ は割り込みとも書き換えるので、割り込みを止めて読み出す
    const std::uint32_t prev = irq_disable();
    const std::uint8_t p = pending_;
    Half h = Half::kNone;
    if (p & 1) {
        h = Half::kFirst;
        pending_ = p & ~1u;
    } else if (p & 2) {
        h = Half::kSecond;
        pending_ = p & ~2u;
    }
    irq_restore(prev);
    return h;
}

void I2sOut::commit(Half h) {
    std::int32_t *b = buffer(h);
    for (std::size_t i = 0; i < kSamplesPerHalf; ++i) {
        const std::uint32_t u = static_cast<std::uint32_t>(b[i]);
        b[i] = static_cast<std::int32_t>((u << 16) | (u >> 16));
    }
}

// 前半を送り終えた (HT) → 前半を書き換えてよい。後半を送り終えた (TC) → 後半
void I2sOut::handle_irq() {
    if (!g_instance) return;
    const std::uint32_t flags = reg(kDmaIntfr);
    std::uint8_t bits = 0;
    if (flags & kFlagHt) bits |= 1;
    if (flags & kFlagTc) bits |= 2;
    reg(kDmaIntfcr) = flags & kFlagAll;
    if (g_instance->pending_ & bits) g_instance->overruns_ = g_instance->overruns_ + 1;  // 前の通知が未処理 = 書き込みが間に合っていない
    g_instance->pending_ = g_instance->pending_ | bits;
    if (g_instance->hook_) g_instance->hook_(g_instance->hook_arg_);
}

}  // namespace io

// DMA1 チャネル 5 の割り込み (startup.S のベクタテーブルから弱シンボルを置き換える)
extern "C" __attribute__((interrupt)) void DMA1_Channel5_IRQHandler() {
    io::I2sOut::handle_irq();
}
