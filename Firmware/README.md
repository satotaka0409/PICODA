# USB-Sounder Firmware (WCH CH32V305CCT6 / QingKe V4F RISC-V)

## 必要なもの
- CMake 3.20+ / Ninja
- RISC-V GCC (`riscv-none-elf-gcc`、xPack riscv-none-elf-gcc 推奨。MounRiver Studio 付属品も可。接頭辞が違う場合は `-DCH32_TOOLCHAIN_PREFIX=riscv-none-embed-` など)
- 書き込み: WCH-LinkE + [wlink](https://github.com/ch32-rs/wlink) または MounRiver Studio / WCHISPTool

ベンダ SDK には依存せず、レジスタを直接操作する（`src/board.cpp`、`src/startup.S`、`ld/ch32v305.ld`）。

## ビルド
```powershell
cd Firmware
cmake --preset debug      # または release
cmake --build --preset debug
```
成果物: `build/<preset>/usb_sounder_fw.{elf,bin,hex}`

## 書き込み
```powershell
wlink flash build/release/usb_sounder_fw.bin
```

## リリース
1. [VERSION](VERSION) を更新してコミット
2. タグを作成して push: `git tag fw-v<VERSION>; git push origin fw-v<VERSION>`
3. GitHub Actions が Release ビルドを行い、`usb_sounder_fw-<VERSION>.bin/.hex/.elf` と `SHA256SUMS` を GitHub Release に添付

ローカルでの確認: `./release.ps1`（`dist/` に出力）

## 構成
- `src/version.h.in` → ビルド時に `USB_SOUNDER_FW_VERSION` / `USB_SOUNDER_FW_GIT_HASH` を生成
- メモリ: Flash 256KB / SRAM 64KB（CCT6 の工場出荷時設定）。オプションバイトで Flash/SRAM 配分を変えた場合は `ld/ch32v305.ld` の `FLASH_SIZE` / `RAM_SIZE` を合わせる
- stdio は USART1 (PA9 TX / PA10 RX, 115200bps)。USB は内蔵 USB-HS PHY を使う (外付け PHY は不要)
- ピン割り当て（UART・LED=PC1）とクロック（HSI 8MHz）は仮。基板確定後に `src/board.hpp` を更新する
