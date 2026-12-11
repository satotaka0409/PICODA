#pragma once

#include <cstdint>

namespace file_sys {

constexpr std::uint32_t kSectorSize = 512;

// ブロックデバイスの抽象 (1 セクタ = 512 バイト)。ファイルシステムはこの上に載る。
class BlockDevice {
public:
    virtual ~BlockDevice() = default;

    // 1 セクタ読み書き。成功で true
    virtual bool read_sector(std::uint32_t lba, std::uint8_t *buf) = 0;
    virtual bool write_sector(std::uint32_t lba, const std::uint8_t *buf) = 0;

    // 総セクタ数
    virtual std::uint32_t sector_count() = 0;
};

}  // namespace file_sys
