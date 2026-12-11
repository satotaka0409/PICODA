#include "self_update.hpp"

#include "../chips/w25q16.hpp"
#include "../io/mmio.hpp"
#include "../io/pins.hpp"
#include "../util/crc32.hpp"

namespace self_update {
namespace {

using flash_store::Result;

// ---- 内蔵 Flash (WCH FPEC) / SPI1 / GPIO のレジスタ。RAM 関数からは定数だけを使う ----
constexpr std::uintptr_t kFlashBase = 0x40022000;
constexpr std::uintptr_t kFlKeyr = kFlashBase + 0x04;
constexpr std::uintptr_t kFlStatr = kFlashBase + 0x0C;
constexpr std::uintptr_t kFlCtlr = kFlashBase + 0x10;
constexpr std::uintptr_t kFlAddr = kFlashBase + 0x14;
constexpr std::uintptr_t kFlModeKeyr = kFlashBase + 0x24;
constexpr std::uint32_t kKey1 = 0x45670123;
constexpr std::uint32_t kKey2 = 0xCDEF89AB;
constexpr std::uint32_t kCtlrLock = 1u << 7;
constexpr std::uint32_t kCtlrFlock = 1u << 15;
constexpr std::uint32_t kCtlrStrt = 1u << 6;
constexpr std::uint32_t kCtlrPageEr = 1u << 17;
constexpr std::uint32_t kCtlrPagePg = 1u << 16;
constexpr std::uint32_t kCtlrPgStrt = 1u << 21;
constexpr std::uint32_t kStatrBsy = 1u << 0;
constexpr std::uint32_t kStatrWrBsy = 1u << 1;
constexpr std::uint32_t kInternalBase = 0x08000000;  // 0x00000000 のエイリアス
constexpr std::uint32_t kPageBytes = 256;

constexpr std::uintptr_t kSpi1Statr = 0x40013000 + 0x08;
constexpr std::uintptr_t kSpi1Datar = 0x40013000 + 0x0C;
constexpr std::uint32_t kSpiRxne = 1u << 0;
constexpr std::uint32_t kSpiTxe = 1u << 1;
constexpr std::uintptr_t kFlashCsBshr = io::hw::gpio_base(io::pins::kFlashCsPort) + 0x10;
constexpr std::uint32_t kFlashCsHigh = 1u << io::pins::kFlashCsPin;
constexpr std::uint32_t kFlashCsLow = 1u << (io::pins::kFlashCsPin + 16);

constexpr std::uintptr_t kPficCfgr = 0xE000E048;
constexpr std::uint32_t kPficReset = 0xBEEF0080;  // boot_request.cpp と同じソフトウェアリセット

constexpr unsigned kRetry = 3;

#define RAMFUNC __attribute__((section(".ramfunc"), noinline, used, \
                               optimize("O2", "no-tree-loop-distribute-patterns")))
#define RAMINLINE __attribute__((always_inline)) inline

RAMINLINE volatile std::uint32_t &r32(std::uintptr_t a) { return *reinterpret_cast<volatile std::uint32_t *>(a); }

RAMINLINE std::uint8_t spi_xfer(std::uint8_t tx) {
    while (!(r32(kSpi1Statr) & kSpiTxe)) {
    }
    r32(kSpi1Datar) = tx;
    while (!(r32(kSpi1Statr) & kSpiRxne)) {
    }
    return static_cast<std::uint8_t>(r32(kSpi1Datar));
}

// 外付け Flash から 256 バイト読む (SD の CS は呼び出し側で High 済み)
RAMINLINE void ext_read_page(std::uint32_t addr, std::uint32_t *dst) {
    r32(kFlashCsBshr) = kFlashCsLow;
    spi_xfer(chips::w25q16::kCmdRead);
    spi_xfer(static_cast<std::uint8_t>(addr >> 16));
    spi_xfer(static_cast<std::uint8_t>(addr >> 8));
    spi_xfer(static_cast<std::uint8_t>(addr));
    for (unsigned i = 0; i < kPageBytes / 4; ++i) {
        std::uint32_t w = spi_xfer(0xFF);
        w |= static_cast<std::uint32_t>(spi_xfer(0xFF)) << 8;
        w |= static_cast<std::uint32_t>(spi_xfer(0xFF)) << 16;
        w |= static_cast<std::uint32_t>(spi_xfer(0xFF)) << 24;
        dst[i] = w;
    }
    r32(kFlashCsBshr) = kFlashCsHigh;
}

// 内蔵 Flash の 1 ページ (256B) を 消去 → 書き込み → 読み戻し。成功で true
RAMINLINE bool int_write_page(std::uint32_t addr, const std::uint32_t *src) {
    r32(kFlCtlr) |= kCtlrPageEr;
    r32(kFlAddr) = addr;
    r32(kFlCtlr) |= kCtlrStrt;
    while (r32(kFlStatr) & kStatrBsy) {
    }
    r32(kFlCtlr) &= ~kCtlrPageEr;

    r32(kFlCtlr) |= kCtlrPagePg;
    while (r32(kFlStatr) & (kStatrBsy | kStatrWrBsy)) {
    }
    for (unsigned i = 0; i < kPageBytes / 4; ++i) {
        r32(addr + i * 4) = src[i];
        while (r32(kFlStatr) & kStatrWrBsy) {
        }
    }
    r32(kFlCtlr) |= kCtlrPgStrt;
    while (r32(kFlStatr) & kStatrBsy) {
    }
    r32(kFlCtlr) &= ~kCtlrPagePg;

    for (unsigned i = 0; i < kPageBytes / 4; ++i) {
        if (r32(addr + i * 4) != src[i]) return false;
    }
    return true;
}

// 内蔵 Flash を書き換えるので、この関数と呼び先はすべて RAM 上に置く。失敗してもリセットするしかない
RAMFUNC [[noreturn]] void ram_apply(std::uint32_t pages) {
    asm volatile("csrci mstatus, 8");  // MIE=0
    r32(kFlKeyr) = kKey1;
    r32(kFlKeyr) = kKey2;
    r32(kFlModeKeyr) = kKey1;
    r32(kFlModeKeyr) = kKey2;

    std::uint32_t page[kPageBytes / 4];
    for (std::uint32_t p = 0; p < pages; ++p) {
        ext_read_page(kStageBase + p * kPageBytes, page);
        for (unsigned t = 0; t < kRetry; ++t) {
            if (int_write_page(kInternalBase + p * kPageBytes, page)) break;
        }
    }

    r32(kFlCtlr) |= kCtlrFlock;
    r32(kFlCtlr) |= kCtlrLock;
    r32(kPficCfgr) = kPficReset;
    while (true) {
    }
}

std::uint32_t le32(const std::uint8_t *p) {
    return static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1]) << 8) |
           (static_cast<std::uint32_t>(p[2]) << 16) | (static_cast<std::uint32_t>(p[3]) << 24);
}

}  // namespace

Result stage_from_sd(file_sys::Fat32 &fs, std::uint8_t *buf, std::uint32_t &size) {
    using flash_store::kChunkBytes;
    file_sys::File f;
    const file_sys::Error e = fs.open(kFile, file_sys::kOpenRead, f);
    if (e == file_sys::Error::kNotFound) return Result::kNoFile;
    if (e != file_sys::Error::kOk) return Result::kNoCard;

    const std::uint32_t total = f.size();
    if (total < kMinBytes || total > kMaxBytes) {
        f.close();
        return Result::kBadFile;
    }

    // 1. 先頭 (リセットベクタ) が空でないことと、全体の CRC32 を求める。読み出しは 2 回目に再度行う
    std::uint32_t n = 0;
    std::uint32_t crc = 0;
    for (std::uint32_t remaining = total, first = 1; remaining > 0; first = 0) {
        const std::uint32_t want = remaining < kChunkBytes ? remaining : kChunkBytes;
        if (f.read(buf, want, n) != file_sys::Error::kOk || n != want) {
            f.close();
            return Result::kNoCard;
        }
        if (first && le32(buf) == 0xFFFFFFFFu) {
            f.close();
            return Result::kBadFile;
        }
        crc = util::crc32_update(crc, buf, want);
        remaining -= want;
    }

    // 2. 外付け Flash の退避領域へ書く
    for (std::uint32_t off = 0; off < total; off += chips::w25q16::kSectorSize) {
        if (!chips::w25q16::erase_sector(kStageBase + off)) {
            f.close();
            return Result::kFlashFail;
        }
    }
    if (f.seek(0) != file_sys::Error::kOk) {
        f.close();
        return Result::kNoCard;
    }
    std::uint32_t addr = kStageBase;
    for (std::uint32_t remaining = total; remaining > 0;) {
        const std::uint32_t want = remaining < kChunkBytes ? remaining : kChunkBytes;
        if (f.read(buf, want, n) != file_sys::Error::kOk || n != want) {
            f.close();
            return Result::kNoCard;
        }
        if (!chips::w25q16::write(addr, buf, want)) {
            f.close();
            return Result::kFlashFail;
        }
        addr += want;
        remaining -= want;
    }
    f.close();

    // 3. 読み戻して照合する
    std::uint32_t back = 0;
    addr = kStageBase;
    for (std::uint32_t remaining = total; remaining > 0;) {
        const std::uint32_t want = remaining < kChunkBytes ? remaining : kChunkBytes;
        chips::w25q16::read(addr, buf, want);
        back = util::crc32_update(back, buf, want);
        addr += want;
        remaining -= want;
    }
    if (back != crc) return Result::kFlashFail;
    size = total;
    return Result::kOk;
}

void apply(std::uint32_t size) {
    ram_apply((size + kPageBytes - 1) / kPageBytes);
}

}  // namespace self_update
