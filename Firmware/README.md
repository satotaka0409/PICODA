# PICODA Firmware (Raspberry Pi Pico 2 / RP2350)

## 必要なもの
- CMake 3.13+ / Ninja
- Arm GNU Toolchain (`arm-none-eabi-gcc`)
- Pico SDK 2.x（`PICO_SDK_PATH` を設定。未設定なら `-DPICO_SDK_FETCH_FROM_GIT=ON` で自動取得）

VS Code の「Raspberry Pi Pico」拡張を入れると上記を自動導入できます。

## ビルド
```powershell
cd Firmware
cmake --preset debug      # または release
cmake --build --preset debug
```
成果物: `build/<preset>/picoda_fw.uf2`。BOOTSEL 押下で接続した Pico 2 にコピーして書き込み。

## リリース
1. [VERSION](VERSION) を更新してコミット
2. タグを作成して push: `git tag fw-v<VERSION>; git push origin fw-v<VERSION>`
3. GitHub Actions が Release ビルドを行い、`picoda_fw-<VERSION>.uf2/.elf` と `SHA256SUMS` を GitHub Release に添付

ローカルでの確認: `./release.ps1`（`dist/` に出力）

## 構成
- `src/version.h.in` → ビルド時に `PICODA_FW_VERSION` / `PICODA_FW_GIT_HASH` を生成
- stdio は UART のみ（USB は USB3300 HighSpeed 用に空けておく）
