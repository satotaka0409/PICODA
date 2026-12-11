#include "boot_request.hpp"

#include "../io/mmio.hpp"

namespace app {

namespace {

struct Request {
    std::uint32_t magic;
    std::uint32_t mode;
    std::uint32_t check;  // ~mode。電源投入直後の不定値を弾くための二重チェック
};

constexpr std::uint32_t kMagic = 0x42524551;  // "BREQ"

__attribute__((section(".noinit"))) volatile Request g_request;

// PFIC: CFGR = KEY3 (0xBEEF) | SYSRESET (bit7) でシステムリセット
constexpr std::uintptr_t kPficCfgr = 0xE000E048;
constexpr std::uint32_t kPficResetSys = 0xBEEF0080;

}  // namespace

ModeId take_boot_request() {
    ModeId mode = ModeId::kMenu;
    if (g_request.magic == kMagic && g_request.check == ~g_request.mode) {
        mode = static_cast<ModeId>(g_request.mode);
    }
    g_request.magic = 0;
    return mode;
}

void reset_into(ModeId mode) {
    g_request.mode = static_cast<std::uint32_t>(mode);
    g_request.check = ~g_request.mode;
    g_request.magic = kMagic;
    io::hw::reg(kPficCfgr) = kPficResetSys;
    while (true) {
    }
}

}  // namespace app
