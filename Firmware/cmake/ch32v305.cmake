set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR riscv32)

# xPack riscv-none-elf-gcc / MounRiver Studio 付属 GCC など PATH 上のツールチェーンを使う
set(CH32_TOOLCHAIN_PREFIX "riscv-none-elf-" CACHE STRING "Toolchain prefix")

set(CMAKE_C_COMPILER   ${CH32_TOOLCHAIN_PREFIX}gcc)
set(CMAKE_CXX_COMPILER ${CH32_TOOLCHAIN_PREFIX}g++)
set(CMAKE_ASM_COMPILER ${CH32_TOOLCHAIN_PREFIX}gcc)
set(CMAKE_OBJCOPY      ${CH32_TOOLCHAIN_PREFIX}objcopy CACHE INTERNAL "")
set(CMAKE_SIZE         ${CH32_TOOLCHAIN_PREFIX}size CACHE INTERNAL "")

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# QingKe V4F。FPU は使わない (soft-float) ため mstatus.FS の設定は不要
set(CH32_ARCH_FLAGS "-march=rv32imac_zicsr -mabi=ilp32 -msmall-data-limit=8")
set(CMAKE_C_FLAGS_INIT   "${CH32_ARCH_FLAGS} -ffunction-sections -fdata-sections")
set(CMAKE_CXX_FLAGS_INIT "${CH32_ARCH_FLAGS} -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti")
set(CMAKE_ASM_FLAGS_INIT "${CH32_ARCH_FLAGS}")
