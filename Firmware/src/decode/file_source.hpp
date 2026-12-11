#pragma once

#include "../file_sys/fat32.hpp"
#include "decoder.hpp"

namespace decode {

// file_sys::File (開いた状態) を ByteSource として使うアダプタ
class FileSource final : public ByteSource {
public:
    explicit FileSource(file_sys::File &file) : file_(file) {}

    std::size_t read(void *buf, std::size_t len) override {
        std::uint32_t n = 0;
        if (file_.read(buf, static_cast<std::uint32_t>(len), n) != file_sys::Error::kOk) return 0;
        return n;
    }
    bool seek(std::uint32_t pos) override { return file_.seek(pos) == file_sys::Error::kOk; }
    std::uint32_t tell() const override { return file_.tell(); }
    std::uint32_t size() const override { return file_.size(); }

private:
    file_sys::File &file_;
};

}  // namespace decode
