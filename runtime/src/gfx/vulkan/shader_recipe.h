#pragma once

#include <cstdint>
#include <utility>
#include <vector>

namespace gfxvk::recipe {

constexpr uint32_t kShader = 11;
constexpr uint32_t kPipe = 12;
constexpr uint32_t kNoLink = 0xffffffffu;
constexpr int kAttrN = 14;
constexpr int kMaxAttrs = 64;
constexpr int kMaxRegs = 16384;
constexpr uint32_t kMaxCode = 1024 * 1024;

struct Attr {
    int32_t v[kAttrN]{};
};

struct Shader {
    uint32_t vertex = 0;
    uint32_t linked = kNoLink;
    std::vector<uint8_t> code;
    std::vector<Attr> attrs;
    std::vector<std::pair<uint32_t, uint32_t>> regs;
};

struct Pipe {
    uint32_t vs = 0, ps = 0, topology = 0;
    uint32_t color_fmt[8]{};
    uint32_t color_kind[8]{255, 255, 255, 255, 255, 255, 255, 255};
    uint32_t depth_fmt = 0, depth_flags = 0;
    std::vector<std::pair<uint32_t, uint32_t>> regs;
};

uint64_t prog_hash(const uint8_t* data, size_t size);
bool encode_shader(const Shader& in, std::vector<uint8_t>& raw);
bool decode_shader(const uint8_t* raw, size_t size, Shader& out);
bool encode_pipe(const Pipe& in, std::vector<uint8_t>& raw);
bool decode_pipe(const uint8_t* raw, size_t size, Pipe& out);

bool append_record(std::vector<uint8_t>& file, uint32_t type, const std::vector<uint8_t>& raw);

struct Stored {
    uint32_t type = 0;
    std::vector<uint8_t> raw;
};
bool read_records(const uint8_t* data, size_t size, std::vector<Stored>& out);
bool count_records(const uint8_t* data, size_t size, size_t* shaders, size_t* pipelines);

}
