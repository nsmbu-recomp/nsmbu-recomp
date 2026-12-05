#include "core/env.h"
#include "gfx/vulkan/bc_reference.h"
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static std::vector<std::string> g_logs;

void log_msg(const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    g_logs.emplace_back(buf);
    std::fprintf(stderr, "%s\n", buf);
}

static void put_env(const char* name, const char* value) {
#ifdef _WIN32
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}

static void clear_env(const char* name) {
#ifdef _WIN32
    _putenv_s(name, "");
#else
    unsetenv(name);
#endif
}

int main() {
    clear_env(env::ODIN.name());
    clear_env(env::ODIN_ONLY.name());

    using namespace gfxvk::bc;

    uint8_t redgreen[8]={0,0xf8,0xe0,7,0xe4,0xe4,0xe4,0xe4};
    assert((pixel(redgreen,1,false,0)==std::array<uint8_t,4>{255,0,0,255}));
    assert((pixel(redgreen,1,false,1)==std::array<uint8_t,4>{0,255,0,255}));
    assert((pixel(redgreen,1,false,2)==std::array<uint8_t,4>{170,85,0,255}));
    assert((pixel(redgreen,1,false,3)==std::array<uint8_t,4>{85,170,0,255}));
    uint8_t transparent[8]={0,0,255,255,255,255,255,255};
    assert((pixel(transparent,1,false,0)==std::array<uint8_t,4>{0,0,0,0}));
    for(unsigned type=1;type<=5;++type) {
        std::vector<uint8_t> blocks(block_bytes(type)*8,0);
        auto decoded=decode(blocks,7,5,2,type);assert(decoded.size()==7*5*2*4);
        for(unsigned n=0;n<decoded.size()/4;++n)assert(decoded[4*n]==0);
        if(type>=4) {std::fill(blocks.begin(),blocks.end(),128);auto p=pixel(blocks.data(),type,true,0);assert(p[0]==129&&p[3]==127);}
    }
    uint8_t alpha[8]={0,255,6,0,0,0,0,0};assert(channel(alpha,0,false)==0);
    alpha[2]=7;assert(channel(alpha,0,false)==255);
    alpha[0]=128;alpha[1]=127;alpha[2]=6;assert(channel(alpha,0,true)==-127);
    alpha[2]=7;assert(channel(alpha,0,true)==127);
    bool rejected=false;try{decode({},4,4,1,1);}catch(...){rejected=true;}assert(rejected);

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    assert((pixel(redgreen,1,false,0)==std::array<uint8_t,4>{255,0,0,255}));
    assert((pixel(redgreen,1,false,1)==std::array<uint8_t,4>{0,255,0,255}));
    assert((pixel(redgreen,1,false,2)==std::array<uint8_t,4>{170,85,0,255}));
    assert((pixel(redgreen,1,false,3)==std::array<uint8_t,4>{85,170,0,255}));
    assert((pixel(transparent,1,false,0)==std::array<uint8_t,4>{0,0,0,0}));
    {
        std::vector<uint8_t> blocks4(block_bytes(4), 128);
        auto p4 = pixel(blocks4.data(), 4, true, 0);
        assert(p4[0] == 129 && p4[3] == 127);
        std::vector<uint8_t> blocks5(block_bytes(5), 128);
        auto p5 = pixel(blocks5.data(), 5, true, 0);
        assert(p5[0] == 129 && p5[3] == 127);
    }
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    assert((pixel(redgreen,1,false,0)==std::array<uint8_t,4>{255,0,0,255}));
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif

    clear_env(env::ODIN_ONLY.name());

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    {
        uint8_t alpha[8] = {0, 255, 6, 0, 0, 0, 0, 0};
        assert(channel(alpha, 0, false) == 0);
        alpha[2] = 7;
        assert(channel(alpha, 0, false) == 255);
        alpha[0] = 128;
        alpha[1] = 127;
        alpha[2] = 6;
        assert(channel(alpha, 0, true) == -127);
        alpha[2] = 7;
        assert(channel(alpha, 0, true) == 127);
    }
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    {
        uint8_t alpha[8] = {0, 255, 6, 0, 0, 0, 0, 0};
        assert(channel(alpha, 0, false) == 0);
    }
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif

    clear_env(env::ODIN_ONLY.name());

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    for (unsigned type = 1; type <= 5; ++type) {
        std::vector<uint8_t> blocks(block_bytes(type) * 8, 0);
        auto decoded = decode(blocks, 7, 5, 2, type);
        assert(decoded.size() == 7 * 5 * 2 * 4);
        for (unsigned n = 0; n < decoded.size() / 4; ++n)
            assert(decoded[4 * n] == 0);
    }
    {
        bool rejected = false;
        try {
            decode({}, 4, 4, 1, 1);
        } catch (...) {
            rejected = true;
        }
        assert(rejected);
    }
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    {
        std::vector<uint8_t> blocks(block_bytes_cxx(1) * 8, 0);
        auto decoded = decode(blocks, 7, 5, 2, 1);
        assert(decoded.size() == 7 * 5 * 2 * 4);
    }
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif

    clear_env(env::ODIN_ONLY.name());

    put_env(env::ODIN.name(), "1");
    g_logs.clear();
    assert(block_bytes(1) == 8);
    assert(block_bytes(4) == 8);
    assert(block_bytes(2) == 16);
    assert(block_bytes(3) == 16);
    assert(block_bytes(5) == 16);
    assert(block_bytes(0) == 16);
    assert(g_logs.empty());

    clear_env(env::ODIN.name());
    put_env(env::ODIN_ONLY.name(), "1");
    env::odin_only_fallback_count() = 0;
    g_logs.clear();
    assert(block_bytes(1) == 8);
#if NSMBU_HAS_ODIN
    assert(!g_logs.empty());
    for (const std::string& line : g_logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(g_logs.empty());
#endif

    clear_env(env::ODIN_ONLY.name());

    std::puts("bc_reference_test: ok");
    return 0;
}