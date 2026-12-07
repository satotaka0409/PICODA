cmake_minimum_required(VERSION 3.13)

set(PICO_BOARD pico2 CACHE STRING "Target board")
set(PICO_PLATFORM rp2350-arm-s CACHE STRING "Target platform")

include(pico_sdk_import.cmake)

# VERSION ファイルを唯一のバージョン元とする
file(STRINGS ${CMAKE_CURRENT_LIST_DIR}/VERSION PICODA_FW_VERSION LIMIT_COUNT 1)

project(picoda_fw VERSION ${PICODA_FW_VERSION} LANGUAGES C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# リリース識別用の git 情報（取得できない場合は unknown）
find_package(Git QUIET)
set(PICODA_FW_GIT_HASH "unknown")
if (GIT_FOUND)
    execute_process(
        COMMAND ${GIT_EXECUTABLE} describe --always --dirty
        WORKING_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}
        OUTPUT_VARIABLE _hash
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET)
    if (_hash)
        set(PICODA_FW_GIT_HASH ${_hash})
    endif ()
endif ()
configure_file(src/version.h.in ${CMAKE_CURRENT_BINARY_DIR}/generated/version.h @ONLY)

pico_sdk_init()

# 基本初期化（ピン定義・UART・LED）。本体とテストで共用
add_library(picoda_board STATIC src/board.cpp)
target_include_directories(picoda_board PUBLIC src ${CMAKE_CURRENT_BINARY_DIR}/generated)
target_compile_options(picoda_board PRIVATE -Wall -Wextra)
target_link_libraries(picoda_board PUBLIC pico_stdlib)

add_executable(picoda_fw src/main.cpp)
target_compile_options(picoda_fw PRIVATE -Wall -Wextra)
target_link_libraries(picoda_fw PRIVATE picoda_board)

# デバッグ出力は UART のみ（USB は将来 USB3300 HighSpeed 用に使うため）
pico_enable_stdio_uart(picoda_fw 1)
pico_enable_stdio_usb(picoda_fw 0)

option(PICODA_BUILD_TESTS "Build sample/test programs under test/" ON)
if (PICODA_BUILD_TESTS)
    add_subdirectory(test)
endif ()

pico_add_extra_outputs(picoda_fw)

# リリース成果物: picoda_fw-<version>.uf2
add_custom_command(TARGET picoda_fw POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
        $<TARGET_FILE_DIR:picoda_fw>/picoda_fw.uf2
        $<TARGET_FILE_DIR:picoda_fw>/picoda_fw-${PROJECT_VERSION}.uf2
    VERBATIM)
