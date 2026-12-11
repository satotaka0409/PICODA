#pragma once

#include "block_device.hpp"

namespace file_sys {

// SD カード (chips::sd_card, SPI モード) のブロックデバイス実装
class SdBlockDevice : public BlockDevice {
public:
    // カードを初期化して容量を取得する。カードが無い/失敗なら false
    bool init();

    bool read_sector(std::uint32_t lba, std::uint8_t *buf) override;
    bool write_sector(std::uint32_t lba, const std::uint8_t *buf) override;
    std::uint32_t sector_count() override { return sectors_; }

private:
    std::uint32_t sectors_ = 0;
};

}  // namespace file_sys
