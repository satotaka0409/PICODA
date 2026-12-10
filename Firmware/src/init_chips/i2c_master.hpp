#pragma once

#include <cstddef>
#include <cstdint>

#include "mmio.hpp"

namespace init_chips {

// I2C マスタ (ポーリング方式)。I2C1 は PB8/PB9 にリマップ、I2C2 は PB10/PB11
enum class I2cBus { kI2c1, kI2c2 };

enum class I2cSpeed : std::uint32_t { kStandard100k = 100000, kFast400k = 400000 };

// バスの GPIO / クロック / ペリフェラルを初期化する (Fast mode は 400kHz)
void i2c_init(I2cBus bus, I2cSpeed speed = I2cSpeed::kFast400k);

// 書き込み。デバイスが ACK を返さない・タイムアウトなら false
bool i2c_write(I2cBus bus, std::uint8_t addr7, const std::uint8_t *data, std::size_t len);

// 書き込み後に Repeated START で読み出す (レジスタ読み出し用)
bool i2c_write_read(I2cBus bus, std::uint8_t addr7, const std::uint8_t *wdata, std::size_t wlen,
                    std::uint8_t *rdata, std::size_t rlen);

// 1 バイトのレジスタ書き込み (reg, value の 2 バイト)
inline bool i2c_write_reg(I2cBus bus, std::uint8_t addr7, std::uint8_t reg, std::uint8_t value) {
    const std::uint8_t buf[2] = {reg, value};
    return i2c_write(bus, addr7, buf, sizeof buf);
}

inline bool i2c_read_reg(I2cBus bus, std::uint8_t addr7, std::uint8_t reg, std::uint8_t &value) {
    return i2c_write_read(bus, addr7, &reg, 1, &value, 1);
}

}  // namespace init_chips
