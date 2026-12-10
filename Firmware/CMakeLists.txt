cmake_minimum_required(VERSION 3.20)

# ツールチェーン指定は project() より前に必要（プリセットでも指定）
if (NOT CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_LIST_DIR}/cmake/ch32v305.cmake)
endif ()

# VERSION ファイルを唯一のバージョン元とする
file(STRINGS ${CMAKE_CURRENT_LIST_DIR}/VERSION USB_SOUNDER_FW_VERSION LIMIT_COUNT 1)

project(usb_sounder_fw VERSION ${USB_SOUNDER_FW_VERSION} LANGUAGES C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# リリース識別用の git 情報（取得できない場合は unknown）
find_package(Git QUIET)
set(USB_SOUNDER_FW_GIT_HASH "unknown")
if (GIT_FOUND)
    execute_process(
        COMMAND ${GIT_EXECUTABLE} describe --always --dirty
        WORKING_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}
        OUTPUT_VARIABLE _hash
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET)
    if (_hash)
        set(USB_SOUNDER_FW_GIT_HASH ${_hash})
    endif ()
endif ()
configure_file(src/version.h.in ${CMAKE_CURRENT_BINARY_DIR}/generated/version.h @ONLY)

# 基本初期化（クロック・UART・LED）。本体とテストで共用
add_library(usb_sounder_board STATIC src/board.cpp src/startup.S)
target_include_directories(usb_sounder_board PUBLIC src ${CMAKE_CURRENT_BINARY_DIR}/generated)
target_compile_options(usb_sounder_board PRIVATE -Wall -Wextra)

# 実行ファイル共通設定: リンカスクリプト・.bin/.hex 生成
function(usb_sounder_add_firmware name)
    add_executable(${name} ${ARGN})
    target_compile_options(${name} PRIVATE -Wall -Wextra)
    target_link_libraries(${name} PRIVATE usb_sounder_board)
    target_link_options(${name} PRIVATE
        -T${CMAKE_SOURCE_DIR}/ld/ch32v305.ld
        -nostartfiles --specs=nano.specs
        -Wl,--gc-sections -Wl,-Map=${name}.map)
    set_target_properties(${name} PROPERTIES SUFFIX ".elf"
        LINK_DEPENDS ${CMAKE_SOURCE_DIR}/ld/ch32v305.ld)
    add_custom_command(TARGET ${name} POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${name}> $<TARGET_FILE_DIR:${name}>/${name}.bin
        COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${name}> $<TARGET_FILE_DIR:${name}>/${name}.hex
        COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${name}>
        VERBATIM)
endfunction()

usb_sounder_add_firmware(usb_sounder_fw src/main.cpp)

add_library(usb_sounder_init_chips STATIC
    src/init_chips/init_chips.cpp
    src/init_chips/ch32v305.cpp
    src/init_chips/i2c_master.cpp
    src/init_chips/spi1.cpp
    src/init_chips/tac5112.cpp
    src/init_chips/mcp4651.cpp
    src/init_chips/ssd1306.cpp
    src/init_chips/w25q16.cpp
    src/init_chips/sd_card.cpp
    src/init_chips/ws2812.cpp)
target_include_directories(usb_sounder_init_chips PUBLIC src src/init_chips)
target_link_libraries(usb_sounder_init_chips PUBLIC usb_sounder_board)
target_compile_options(usb_sounder_init_chips PRIVATE -Wall -Wextra)
target_link_libraries(usb_sounder_fw PRIVATE usb_sounder_init_chips)

# リリース成果物: usb_sounder_fw-<version>.bin
add_custom_command(TARGET usb_sounder_fw POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
        $<TARGET_FILE_DIR:usb_sounder_fw>/usb_sounder_fw.bin
        $<TARGET_FILE_DIR:usb_sounder_fw>/usb_sounder_fw-${PROJECT_VERSION}.bin
    VERBATIM)

option(USB_SOUNDER_BUILD_TESTS "Build sample/test programs under test/" ON)
if (USB_SOUNDER_BUILD_TESTS)
    add_subdirectory(test)
endif ()
