#include "gfx/vulkan/compile_journal.h"
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <filesystem>
#include <string>
#include <thread>
void log_msg(const char* fmt, ...) {
    va_list a;
    va_start(a, fmt);
    std::vfprintf(stderr, fmt, a);
    std::fputc('\n', stderr);
    va_end(a);
}
int main(int argc, char** argv) {
    namespace cj = gfxvk::compile_journal;
    namespace fs = std::filesystem;
    const fs::path dir = argc > 1 ? fs::path(argv[1]) : fs::temp_directory_path() / "nsmbu_compile_journal_test";
    fs::remove_all(dir);
    const std::string key = "5143 43050A01 8020D000 v0.2.11 abc123 rt1";
    const uint32_t a[3] = {0x07230203, 1, 2}, b[3] = {0x07230203, 1, 3};
    assert(cj::module_id(a, sizeof a) == cj::module_id(a, sizeof a) && cj::module_id(a, sizeof a) != cj::module_id(b, sizeof b));
    assert(cj::glslang_id("void main(){}", 0) != cj::glslang_id("void main(){}", 4));
    const uint64_t m[2] = {cj::module_id(a, sizeof a), cj::module_id(b, sizeof b)}, r[2] = {m[1], m[0]};
    assert(cj::pipeline_id(m, 2) != cj::pipeline_id(r, 2) && cj::pipeline_id(m, 2) == cj::pipeline_id(m, 2));
    assert(!cj::active() && !cj::left_out(cj::kPipeline, 42));
    cj::begin(cj::kPipeline, 42);
    cj::end();
#ifdef _WIN32
    assert(cj::open(dir.string(), key) == 0 && !cj::active() && !cj::left_out(cj::kPipeline, 42));
    std::puts("compile journal: off on Windows, as designed");
    return 0;
#endif
    assert(cj::open(dir.string(), key) == 0 && cj::active());
    { cj::Scope s(cj::kModule, 7); }
    std::thread([] {
        cj::begin(cj::kPipeline, 0xABCDEF);
        nsmbu_compile_journal_on_crash();
    }).join();
    std::thread([] {
        { cj::Scope s(cj::kGlslang, 99); }
        nsmbu_compile_journal_on_crash();
    }).join();
    cj::close();
    assert(cj::open(dir.string(), key) == 1);
    assert(cj::left_out(cj::kPipeline, 0xABCDEF));
    assert(!cj::left_out(cj::kModule, 0xABCDEF) && !cj::left_out(cj::kModule, 7) && !cj::left_out(cj::kGlslang, 99));
    std::thread([] { cj::begin(cj::kGlslang, 5); nsmbu_compile_journal_on_crash(); }).join();
    cj::close();
    assert(cj::open(dir.string(), key) == 2 && cj::left_out(cj::kGlslang, 5) && cj::left_out(cj::kPipeline, 0xABCDEF));
    cj::close();
    assert(cj::open(dir.string(), key) == 2);
    cj::close();
    assert(cj::open(dir.string(), "5143 43050A01 8020E000 v0.2.11 abc123 rt1") == 0);
    assert(!cj::left_out(cj::kPipeline, 0xABCDEF));
    cj::close();
    fs::remove_all(dir);
    std::puts("compile_journal_test: ok");
}
