# リリースビルドを行い dist\ に uf2/elf/sha256 を集める
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$ver = (Get-Content VERSION -TotalCount 1).Trim()

cmake --preset release
cmake --build --preset release

$out = "build\release"
New-Item -ItemType Directory -Force dist | Out-Null
foreach ($ext in 'uf2', 'elf') {
    Copy-Item "$out\picoda_fw.$ext" "dist\picoda_fw-$ver.$ext" -Force
}
Get-ChildItem dist\picoda_fw-$ver.* | ForEach-Object {
    $h = (Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLower()
    "$h  $($_.Name)"
} | Set-Content "dist\SHA256SUMS-$ver.txt"
Write-Host "dist\ に picoda_fw-$ver を出力しました"
