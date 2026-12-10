#include "tac5112.hpp"

#include "../board.hpp"

namespace init_chips::tac5112 {
namespace {

bool wr(std::uint8_t reg, std::uint8_t value) {
    return i2c_write_reg(kBus, kI2cAddr, reg, value);
}

}  // namespace

bool init(Status *status) {
    i2c_init(kBus);

    // 1. ソフトウェアリセット → スリープ解除
    if (!wr(kSwReset, kSwResetBit)) return false;
    board::delay_ms(kWakeWaitMs);
    if (!wr(kDevMiscCfg, kSleepEnz | kSleepExitVrefEn)) return false;
    board::delay_ms(kConfigWaitMs);

    // 2. クロック / ASI 設定
    bool ok = true;
    if (kControllerMode) {
        ok &= wr(kGpio1Cfg0, kGpio1CfgInput);
        ok &= wr(kIntfCfg0, kCclkSelGpio1);
        ok &= wr(kCntClkCfg2, kCclk24p576Mhz | kPasiController | kFsMode48kFamily);
        ok &= wr(kCntClkCfg3, static_cast<std::uint8_t>(kBclkFsRatio >> 8));
        ok &= wr(kCntClkCfg4, static_cast<std::uint8_t>(kBclkFsRatio & 0xFF));
        ok &= wr(kClkCfg2, kAutoPllFrAllow | kClkSrcFixedCclk);
    } else {
        ok &= wr(kClkCfg2, kAutoPllFrAllow | kClkSrcPasiBclk);
    }
    ok &= wr(kClkCfg0, kSampRate192k);
    ok &= wr(kPasiCfg0, kPasiFormatI2s | kPasiWlen32);

    // 3. 入出力設定: 入力はシングルエンド、出力 OUT1/OUT2 は DAC の差動出力
    ok &= wr(kAdcCh1Cfg0, kAdcInSingleEnded);
    ok &= wr(kAdcCh2Cfg0, kAdcInSingleEnded);
    ok &= wr(kOut1xCfg0, kOutSrcDac | kOutCfgDifferential);
    ok &= wr(kOut2xCfg0, kOutSrcDac | kOutCfgDifferential);
    if (!ok) return false;

    // 4. チャンネル有効化 → 最後にパワーアップ
    if (!wr(kChEn, kInCh1En | kInCh2En | kOutCh1En | kOutCh2En)) return false;
    if (!wr(kPwrCfg, kAdcPdz | kDacPdz)) return false;

    if (status) {
        board::delay_ms(kConfigWaitMs);
        i2c_read_reg(kBus, kI2cAddr, kDevSts0, status->dev_sts0);
        i2c_read_reg(kBus, kI2cAddr, kDevSts1, status->dev_sts1);
    }
    return true;
}

bool sleep() {
    const bool ok = wr(kDevMiscCfg, 0);
    board::delay_ms(kConfigWaitMs);
    return ok;
}

}  // namespace init_chips::tac5112
