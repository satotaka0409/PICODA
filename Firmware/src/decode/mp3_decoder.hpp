#pragma once

#include "decoder.hpp"

namespace decode {

// MP3 (MPEG-1/2/2.5 Layer I/II/III)。minimp3 (CC0) を使う。
//   - 先頭の ID3v2 タグは読み飛ばす
//   - seek() は先頭 (frame = 0) だけ対応 (VBR のシークテーブルは未対応)
//   - total_frames() は不明 (0)
//   - minimp3 は float 演算を使う。CPU は FPU を使わない設定 (soft-float) のため、
//     高いサンプルレートでは実時間で間に合わない可能性がある
class Mp3Decoder final : public Decoder {
public:
    bool open(ByteSource &src) override;
    void close() override;

    std::uint32_t sample_rate() const override { return hz_; }
    std::uint32_t channels() const override { return channels_; }
    std::uint64_t total_frames() const override { return 0; }

    std::size_t read_frames(std::int32_t *out, std::size_t frames) override;
    bool seek(std::uint64_t frame) override;

private:
    struct Impl;
    bool next_frame();
    void refill();

    Impl *impl_ = nullptr;
    ByteSource *src_ = nullptr;
    std::uint32_t hz_ = 0;
    std::uint32_t channels_ = 0;
    std::uint32_t data_start_ = 0;  // ID3v2 の次の位置
};

}  // namespace decode
