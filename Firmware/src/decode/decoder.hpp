#pragma once

#include <cstddef>
#include <cstdint>

// 圧縮音声のデコード側 (MP3 / FLAC)。ヒープは使わず、作業領域は decode::Arena から取る。
namespace decode {

// 入力データの供給元 (ファイルなど)。デコーダは読み出しと位置指定だけを使う
class ByteSource {
public:
    virtual ~ByteSource() = default;
    // 最大 len バイト読んで、読めたバイト数を返す (0 = 終端またはエラー)
    virtual std::size_t read(void *buf, std::size_t len) = 0;
    virtual bool seek(std::uint32_t pos) = 0;  // 先頭からの絶対位置
    virtual std::uint32_t tell() const = 0;
    virtual std::uint32_t size() const = 0;
};

// 出力は常にステレオのインターリーブ (L, R, L, R...)。
// 各サンプルは I2sOut::buffer() と同じ 24bit 左詰めの 32bit (下位 8bit は 0)。モノラルは L = R にする
class Decoder {
public:
    virtual ~Decoder() = default;

    // src は close() まで有効であること。開いたあと、前に開いたデコーダは使えなくなる (Arena を共用するため)
    virtual bool open(ByteSource &src) = 0;
    virtual void close() = 0;

    virtual std::uint32_t sample_rate() const = 0;
    virtual std::uint32_t channels() const = 0;  // 元ファイルのチャンネル数
    virtual std::uint64_t total_frames() const = 0;  // 不明なときは 0

    // 最大 frames フレームを out (frames x 2 サンプル) へ書く。戻り値は書いたフレーム数 (0 = 終端またはエラー)
    virtual std::size_t read_frames(std::int32_t *out, std::size_t frames) = 0;

    // frame 番目のフレームへ移動する。対応しない位置では false
    virtual bool seek(std::uint64_t frame) = 0;
};

}  // namespace decode
