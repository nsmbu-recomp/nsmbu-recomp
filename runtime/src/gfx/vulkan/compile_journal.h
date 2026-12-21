// SPDX-License-Identifier: MPL-2.0
// Issue #53: some GPU driver shader compilers abort the process on a shader.
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

namespace gfxvk::compile_journal {

enum Type : uint32_t { kModule = 1, kPipeline = 2, kGlslang = 3 };

// Opens the journal and returns the number of items left out from the last run.
size_t open(const std::string& dir, const std::string& key);
void close();
using Logger = void (*)(const char* line);
void set_logger(Logger logger);
bool active();

bool left_out(Type type, uint64_t id);
void begin(Type type, uint64_t id);
void end();
struct Scope {
    Scope(Type type, uint64_t id) { begin(type, id); }
    ~Scope() { end(); }
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;
};

uint64_t hash_bytes(const void* data, size_t size, uint64_t seed);
inline uint64_t module_id(const uint32_t* words, size_t bytes) { return hash_bytes(words, bytes, 0x6D6F64756C65ull); }
inline uint64_t glslang_id(const std::string& source, int stage) {
    return hash_bytes(source.data(), source.size(), 0x676C736C00ull + uint64_t(stage));
}
inline uint64_t pipeline_id(const uint64_t* modules, size_t count) {
    return hash_bytes(modules, count * sizeof(uint64_t), 0x7069706500ull);
}

}

extern "C" void nsmbu_compile_journal_on_crash();
