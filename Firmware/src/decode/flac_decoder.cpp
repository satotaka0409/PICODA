#include "flac_decoder.hpp"

#include "arena.hpp"
#include "dr_flac.h"

namespace decode {

namespace {

ByteSource &source(void *user) { return *static_cast<ByteSource *>(user); }

size_t on_read(void *user, void *buf, size_t len) { return source(user).read(buf, len); }

drflac_bool32 on_seek(void *user, int offset, drflac_seek_origin origin) {
    ByteSource &s = source(user);
    std::int64_t base = 0;
    if (origin == DRFLAC_SEEK_CUR) base = s.tell();
    else if (origin == DRFLAC_SEEK_END) base = s.size();
    const std::int64_t pos = base + offset;
    if (pos < 0 || pos > static_cast<std::int64_t>(s.size())) return DRFLAC_FALSE;
    return s.seek(static_cast<std::uint32_t>(pos)) ? DRFLAC_TRUE : DRFLAC_FALSE;
}

drflac_bool32 on_tell(void *user, drflac_int64 *cursor) {
    *cursor = source(user).tell();
    return DRFLAC_TRUE;
}

void *on_malloc(size_t sz, void *) { return Arena::alloc(sz); }
void *on_realloc(void *p, size_t sz, void *) { return Arena::realloc(p, sz); }
void on_free(void *p, void *) { Arena::free(p); }

constexpr std::int32_t kLow8 = ~static_cast<std::int32_t>(0xFF);

}  // namespace

bool FlacDecoder::open(ByteSource &src) {
    close();
    Arena::reset();

    drflac_allocation_callbacks alloc = {nullptr, on_malloc, on_realloc, on_free};
    drflac *f = drflac_open(on_read, on_seek, on_tell, &src, &alloc);
    if (!f) return false;
    if (f->channels == 0 || f->channels > 2) {
        drflac_close(f);
        return false;
    }
    flac_ = f;
    hz_ = f->sampleRate;
    channels_ = f->channels;
    total_ = f->totalPCMFrameCount;
    return true;
}

void FlacDecoder::close() {
    if (flac_) drflac_close(static_cast<drflac *>(flac_));
    flac_ = nullptr;
    hz_ = channels_ = 0;
    total_ = 0;
}

std::size_t FlacDecoder::read_frames(std::int32_t *out, std::size_t frames) {
    if (!flac_) return 0;
    drflac *f = static_cast<drflac *>(flac_);
    const std::size_t n = static_cast<std::size_t>(
        drflac_read_pcm_frames_s32(f, frames, reinterpret_cast<drflac_int32 *>(out)));

    // dr_flac は 32bit フルスケールで返す。I2S は 24bit なので下位 8bit は落とす
    if (channels_ == 2) {
        for (std::size_t i = 0; i < n * 2; ++i) out[i] &= kLow8;
    } else {
        for (std::size_t i = n; i-- > 0;) {  // 後ろから L = R に展開する
            const std::int32_t v = out[i] & kLow8;
            out[i * 2] = v;
            out[i * 2 + 1] = v;
        }
    }
    return n;
}

bool FlacDecoder::seek(std::uint64_t frame) {
    return flac_ && drflac_seek_to_pcm_frame(static_cast<drflac *>(flac_), frame);
}

}  // namespace decode
