#include "mp3_decoder.hpp"

#include <cstring>
#include <new>

#include "arena.hpp"
#include "minimp3.h"

namespace decode {

namespace {

constexpr std::size_t kBufSize = 4096;               // 入力バッファ。1 フレーム (最大約 1.7KB) が確実に収まる大きさ
constexpr std::size_t kRefillBelow = kBufSize / 2;   // 残りがこれを下回ったら補充する
void *g_scratch = nullptr;

inline std::int32_t to_s24_left(float f) {
    f *= 8388608.0f;
    std::int32_t v;
    if (f >= 8388607.0f) v = 8388607;
    else if (f <= -8388608.0f) v = -8388608;
    else v = static_cast<std::int32_t>(f);
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(v) << 8);
}

}  // namespace

// minimp3 のデコード用スクラッチ (third_party/minimp3 のローカルパッチ)
extern "C" void *mp3dec_scratch_buffer(void) { return g_scratch; }

struct Mp3Decoder::Impl {
    mp3dec_t dec;
    alignas(4) std::uint8_t scratch[MP3DEC_SCRATCH_BYTES];
    std::uint8_t buf[kBufSize];
    float pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
    std::size_t buf_len;
    std::size_t buf_pos;
    int pcm_frames;  // デコード済みの 1 フレーム分 (チャンネルあたりのサンプル数)
    int pcm_pos;
    int pcm_channels;
    bool eof;
};

bool Mp3Decoder::open(ByteSource &src) {
    close();
    Arena::reset();
    void *mem = Arena::alloc(sizeof(Impl));
    if (!mem) return false;
    impl_ = static_cast<Impl *>(mem);
    g_scratch = impl_->scratch;
    mp3dec_init(&impl_->dec);
    impl_->buf_len = impl_->buf_pos = 0;
    impl_->pcm_frames = impl_->pcm_pos = 0;
    impl_->pcm_channels = 2;
    impl_->eof = false;
    src_ = &src;

    // ID3v2 タグ (先頭 10 バイト: "ID3", ver, flags, 28bit synchsafe サイズ) を読み飛ばす
    data_start_ = 0;
    std::uint8_t h[10];
    if (src.seek(0) && src.read(h, sizeof h) == sizeof h && h[0] == 'I' && h[1] == 'D' && h[2] == '3') {
        const std::uint32_t body = (static_cast<std::uint32_t>(h[6] & 0x7F) << 21) |
                                   (static_cast<std::uint32_t>(h[7] & 0x7F) << 14) |
                                   (static_cast<std::uint32_t>(h[8] & 0x7F) << 7) | (h[9] & 0x7F);
        data_start_ = 10 + body + ((h[5] & 0x10) ? 10 : 0);
    }
    if (!src.seek(data_start_) || !next_frame()) {
        close();
        return false;
    }
    return true;
}

void Mp3Decoder::close() {
    impl_ = nullptr;
    src_ = nullptr;
    g_scratch = nullptr;
    hz_ = channels_ = 0;
}

void Mp3Decoder::refill() {
    Impl &m = *impl_;
    const std::size_t remain = m.buf_len - m.buf_pos;
    if (remain && m.buf_pos) std::memmove(m.buf, m.buf + m.buf_pos, remain);
    m.buf_pos = 0;
    m.buf_len = remain;
    while (m.buf_len < kBufSize) {
        const std::size_t n = src_->read(m.buf + m.buf_len, kBufSize - m.buf_len);
        if (n == 0) {
            m.eof = true;
            break;
        }
        m.buf_len += n;
    }
}

// 次の 1 フレームをデコードして pcm に置く。終端やデータ不良で見つからなければ false
bool Mp3Decoder::next_frame() {
    Impl &m = *impl_;
    for (;;) {
        if (m.buf_len - m.buf_pos < kRefillBelow && !m.eof) refill();

        mp3dec_frame_info_t info;
        const int samples = mp3dec_decode_frame(&m.dec, m.buf + m.buf_pos, static_cast<int>(m.buf_len - m.buf_pos), m.pcm, &info);
        if (samples > 0) {
            m.buf_pos += static_cast<std::size_t>(info.frame_bytes);
            m.pcm_frames = samples;
            m.pcm_pos = 0;
            m.pcm_channels = info.channels;
            hz_ = static_cast<std::uint32_t>(info.hz);
            channels_ = static_cast<std::uint32_t>(info.channels);
            return true;
        }
        if (info.frame_bytes > 0) {  // フレームではないデータ (タグなど) を読み飛ばした
            m.buf_pos += static_cast<std::size_t>(info.frame_bytes);
            continue;
        }
        if (m.eof) return false;
        m.buf_pos = m.buf_len;  // 同期できるデータが見つからないので捨てて続ける
    }
}

std::size_t Mp3Decoder::read_frames(std::int32_t *out, std::size_t frames) {
    if (!impl_) return 0;
    Impl &m = *impl_;
    std::size_t n = 0;
    while (n < frames) {
        if (m.pcm_pos >= m.pcm_frames && !next_frame()) break;
        const float *p = m.pcm + static_cast<std::size_t>(m.pcm_pos) * static_cast<std::size_t>(m.pcm_channels);
        const std::int32_t l = to_s24_left(p[0]);
        out[n * 2] = l;
        out[n * 2 + 1] = m.pcm_channels > 1 ? to_s24_left(p[1]) : l;
        ++m.pcm_pos;
        ++n;
    }
    return n;
}

bool Mp3Decoder::seek(std::uint64_t frame) {
    if (!impl_ || frame != 0) return false;
    Impl &m = *impl_;
    mp3dec_init(&m.dec);
    m.buf_len = m.buf_pos = 0;
    m.pcm_frames = m.pcm_pos = 0;
    m.eof = false;
    return src_->seek(data_start_);
}

}  // namespace decode
