#pragma once

#include "decoder.hpp"

namespace decode {

// FLAC (ネイティブ FLAC のみ。Ogg FLAC は未対応)。dr_flac (パブリックドメイン / MIT-0) を使う。
//   - 作業領域は decode::Arena。最大ブロックサイズ x チャンネル x 4B が必要なため、
//     4096 サンプルのステレオまで (Arena::kBytes に収まらないファイルは open() が false)
//   - 2ch 以下のみ対応 (3ch 以上は open() が false)
//   - CRC の検査は無効 (DR_FLAC_NO_CRC)
//   - seek() は SEEKTABLE があればそれを使い、なければ先頭から読み進める
class FlacDecoder final : public Decoder {
public:
    bool open(ByteSource &src) override;
    void close() override;

    std::uint32_t sample_rate() const override { return hz_; }
    std::uint32_t channels() const override { return channels_; }
    std::uint64_t total_frames() const override { return total_; }

    std::size_t read_frames(std::int32_t *out, std::size_t frames) override;
    bool seek(std::uint64_t frame) override;

private:
    void *flac_ = nullptr;  // drflac*
    std::uint32_t hz_ = 0;
    std::uint32_t channels_ = 0;
    std::uint64_t total_ = 0;
};

}  // namespace decode
