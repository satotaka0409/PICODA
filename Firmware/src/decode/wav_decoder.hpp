#pragma once

#include "decoder.hpp"

namespace decode {

// WAV (RIFF/WAVE)。リニア PCM 8/16/24/32bit と IEEE float 32bit、1〜2ch に対応 (WAVE_FORMAT_EXTENSIBLE も可)。
// データはデコードせず読み出しながら 24bit 左詰めへ変換する。seek() は任意のフレームへ移動できる。
class WavDecoder final : public Decoder {
public:
    bool open(ByteSource &src) override;
    void close() override;

    std::uint32_t sample_rate() const override { return hz_; }
    std::uint32_t channels() const override { return channels_; }
    std::uint64_t total_frames() const override { return total_; }

    std::size_t read_frames(std::int32_t *out, std::size_t frames) override;
    bool seek(std::uint64_t frame) override;

private:
    struct Impl;
    Impl *impl_ = nullptr;
    ByteSource *src_ = nullptr;
    std::uint32_t hz_ = 0;
    std::uint32_t channels_ = 0;
    std::uint64_t total_ = 0;
};

}  // namespace decode
