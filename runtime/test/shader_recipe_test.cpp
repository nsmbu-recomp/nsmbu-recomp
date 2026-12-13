#include "gfx/vulkan/shader_recipe.h"

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

static void check(bool cond, const char* what) {
    if (!cond) {
        std::fprintf(stderr, "shader_recipe_test: %s\n", what);
        std::exit(1);
    }
}

int main() {
    using namespace gfxvk::recipe;
    std::vector<uint8_t> forty(40);
    for (size_t i = 0; i < forty.size(); ++i) forty[i] = uint8_t(i);
    check(prog_hash(nullptr, 0) == 0xCBF29CE484222325ull, "empty hash");
    check(prog_hash(forty.data(), forty.size()) == 0x3b8c2b60094e03b7ull, "range hash");
    const uint8_t abc[] = {'a', 'b', 'c'};
    check(prog_hash(abc, 3) == 0xce81dc4cbae1e68full, "tail hash");

    Shader shader;
    shader.vertex = 1;
    shader.linked = kNoLink;
    shader.code = {1, 2, 3, 4, 5, 6, 7, 8};
    Attr attr{};
    attr.v[0] = 1;
    attr.v[1] = 4;
    attr.v[2] = 6;
    attr.v[13] = 2;
    shader.attrs.push_back(attr);
    shader.regs = {{0x2000, 9}, {0xA214, 3}};
    std::vector<uint8_t> raw;
    check(encode_shader(shader, raw), "encode shader");
    Shader back;
    check(decode_shader(raw.data(), raw.size(), back), "decode shader");
    check(back.vertex == 1 && back.linked == kNoLink && back.code == shader.code, "shader fields");
    check(back.attrs.size() == 1 && back.attrs[0].v[1] == 4 && back.attrs[0].v[13] == 2, "attrs");
    check(back.regs == shader.regs, "regs");
    check(!decode_shader(raw.data(), raw.size() - 1, back), "short shader");

    Pipe pipe;
    pipe.vs = 1;
    pipe.ps = 2;
    pipe.topology = 3;
    pipe.color_fmt[0] = 37;
    pipe.color_kind[0] = 0;
    pipe.depth_fmt = 126;
    pipe.depth_flags = 3;
    pipe.regs = {{0xA1E4, 4}};
    check(encode_pipe(pipe, raw), "encode pipe");
    Pipe pipe_back;
    check(decode_pipe(raw.data(), raw.size(), pipe_back), "decode pipe");
    check(pipe_back.vs == 1 && pipe_back.ps == 2 && pipe_back.topology == 3, "pipe ids");
    check(pipe_back.color_fmt[0] == 37 && pipe_back.color_kind[1] == 255, "pipe colors");
    check(pipe_back.depth_flags == 3 && pipe_back.regs == pipe.regs, "pipe depth");

    std::vector<uint8_t> file, shader_raw, pipe_raw;
    check(encode_shader(shader, shader_raw) && encode_pipe(pipe, pipe_raw), "bodies");
    check(append_record(file, kShader, shader_raw) && append_record(file, kPipe, pipe_raw), "append");
    std::vector<Stored> stored;
    check(read_records(file.data(), file.size(), stored) && stored.size() == 2, "read");
    check(stored[0].type == kShader && stored[0].raw == shader_raw, "shader record");
    check(stored[1].type == kPipe && stored[1].raw == pipe_raw, "pipe record");
    check(read_records(file.data(), file.size() - 3, stored) && stored.size() == 1, "truncated tail");

    std::puts("shader_recipe_test ok");
    return 0;
}
