#!/usr/bin/env python3
"""JFドット東雲ゴシック12 (東雲フォント、Shinonome Gothic 12dot) の BDF から FONT.BIN を作る。

構造は .cursor/rules/外付けFlash.mdc を参照。
  半角 6x12 : 1 行 1 バイト(bit7 が左端、下位 2 ビットは 0)、12 バイト/文字
  全角 12x12: 1 行 2 バイト(bit15 が左端、下位 4 ビットは 0)、24 バイト/文字

使い方: python make_font.py [-o FONT.BIN] [--version N] [--dump]
"""
import argparse
import struct
import sys
import zlib
from pathlib import Path

HERE = Path(__file__).resolve().parent
SRC = HERE.parent / "third_party" / "shinonome"
MAGIC = b"A5FN"
HEADER_SIZE = 32
MAX_SIZE = 0x70000  # フォントは 0x000000〜0x06FFFF。0x070000〜0x07FFFF は設定ログ


def read_bdf(path):
    """ENCODING -> 行ごとの整数リスト (BBX は全て文字セル全体を使う前提で、幅は FONTBOUNDINGBOX)。"""
    glyphs = {}
    width = height = 0
    enc = None
    rows = None
    bbx = None
    for line in path.read_text(encoding="ascii", errors="replace").splitlines():
        if line.startswith("FONTBOUNDINGBOX"):
            _, w, h, _, _ = line.split()
            width, height = int(w), int(h)
        elif line.startswith("ENCODING"):
            enc = int(line.split()[1])
        elif line.startswith("BBX"):
            bbx = tuple(int(v) for v in line.split()[1:])
        elif line.startswith("BITMAP"):
            rows = []
        elif line.startswith("ENDCHAR"):
            if rows is not None and enc is not None and enc >= 0:
                if bbx and bbx[:2] != (width, height):
                    raise SystemExit(f"{path.name}: ENCODING {enc} の BBX {bbx} は対応外")
                glyphs[enc] = rows
            rows = None
            enc = None
            bbx = None
        elif rows is not None:
            rows.append(int(line.strip(), 16))
    return width, height, glyphs


def pack_rows(rows, width, height):
    """BDF の行 (左詰め、バイト境界) をそのままバイト列にする。"""
    if len(rows) != height:
        raise SystemExit("行数が合わない")
    nbytes = (width + 7) // 8
    out = bytearray()
    for r in rows:
        out += r.to_bytes(nbytes, "big")
    return bytes(out)


def build():
    w1, h1, ascii_g = read_bdf(SRC / "shnm6x12a.bdf")
    _, _, kana_g = read_bdf(SRC / "shnm6x12r.bdf")
    w2, h2, kanji_g = read_bdf(SRC / "shnmk12.bdf")
    assert (w1, h1, w2, h2) == (6, 12, 12, 12)

    # 半角: ASCII 0x20-0x7E (ISO8859-1 版)、半角カナ U+FF61-FF9F (JIS X 0201 の 0xA1-0xDF)
    half = bytearray()
    half_chars = []
    for c in range(0x20, 0x7F):
        half += pack_rows(ascii_g[c], 6, 12)
        half_chars.append(c)
    for c in range(0xA1, 0xE0):
        half += pack_rows(kana_g[c], 6, 12)
        half_chars.append(0xFF61 + (c - 0xA1))
    assert len(half_chars) == 158

    # 全角: 区 1-84 (非漢字 + JIS 第一・第二水準) を区点順に並べる
    full = bytearray()
    index = []
    seen = {}
    n = 0
    for ku in range(1, 85):
        for ten in range(1, 95):
            code = ((ku + 0x20) << 8) | (ten + 0x20)
            if code not in kanji_g:
                continue
            try:
                u = bytes([0x80 | (ku + 0x20), 0x80 | (ten + 0x20)]).decode("euc_jp")
            except UnicodeDecodeError:
                continue
            if len(u) != 1 or ord(u) > 0xFFFF:
                continue
            if ord(u) in seen:
                continue
            seen[ord(u)] = n
            full += pack_rows(kanji_g[code], 12, 12)
            index.append((ord(u), n))
            n += 1
    index.sort()

    idx = b"".join(struct.pack("<HH", u, g) for u, g in index)
    half_off = HEADER_SIZE
    index_off = half_off + len(half)
    full_off = index_off + len(idx)
    body = bytes(half) + idx + bytes(full)
    return half_chars, index, body, index_off, full_off


def make(version):
    half_chars, index, body, index_off, full_off = build()
    total = HEADER_SIZE + len(body)
    if total > MAX_SIZE:
        raise SystemExit(f"サイズ超過: {total} > {MAX_SIZE}")
    data_crc = zlib.crc32(body) & 0xFFFFFFFF
    head = struct.pack("<4sHIIII6x", MAGIC, version, total, data_crc, index_off, full_off)
    head += struct.pack("<I", zlib.crc32(head) & 0xFFFFFFFF)
    assert len(head) == HEADER_SIZE
    return head + body, half_chars, index


def verify(blob):
    """読み戻して CRC と「あ」「音」「A」の引きを確認する。"""
    magic, ver, total, dcrc, ioff, foff = struct.unpack_from("<4sHIIII", blob, 0)
    (hcrc,) = struct.unpack_from("<I", blob, 28)
    assert magic == MAGIC and total == len(blob)
    assert zlib.crc32(blob[:28]) & 0xFFFFFFFF == hcrc
    assert zlib.crc32(blob[HEADER_SIZE:]) & 0xFFFFFFFF == dcrc
    count = (foff - ioff) // 4
    table = [struct.unpack_from("<HH", blob, ioff + 4 * i) for i in range(count)]
    assert [u for u, _ in table] == sorted(u for u, _ in table)

    def full_glyph(ch):
        u = ord(ch)
        lo, hi = 0, count - 1
        while lo <= hi:
            mid = (lo + hi) // 2
            if table[mid][0] == u:
                g = table[mid][1]
                return blob[foff + 24 * g: foff + 24 * (g + 1)]
            if table[mid][0] < u:
                lo = mid + 1
            else:
                hi = mid - 1
        raise AssertionError(f"{ch} が索引に無い")

    def half_glyph(ch):
        u = ord(ch)
        i = u - 0x20 if u < 0x7F else 95 + (u - 0xFF61)
        return blob[HEADER_SIZE + 12 * i: HEADER_SIZE + 12 * (i + 1)]

    return full_glyph, half_glyph, count


def show(glyph, width):
    nb = (width + 7) // 8
    for y in range(12):
        v = int.from_bytes(glyph[y * nb:(y + 1) * nb], "big")
        print("".join("#" if v >> (nb * 8 - 1 - x) & 1 else "." for x in range(width)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-o", "--output", default="FONT.BIN")
    ap.add_argument("--version", type=int, default=1)
    ap.add_argument("--dump", action="store_true", help="確認用に代表文字を表示")
    a = ap.parse_args()

    blob, half_chars, index = make(a.version)
    full_glyph, half_glyph, count = verify(blob)
    for ch in "あ音ー、":
        assert any(any(full_glyph(ch)) for _ in [0]), ch
    Path(a.output).write_bytes(blob)
    print(f"{a.output}: {len(blob)} bytes (上限 {MAX_SIZE}), 半角 {len(half_chars)} 字, 全角 {count} 字")
    if a.dump:
        for ch in "あ音":
            show(full_glyph(ch), 12)
            print()
        for ch in "Aｱ":
            show(half_glyph(ch), 6)
            print()


if __name__ == "__main__":
    sys.exit(main())
