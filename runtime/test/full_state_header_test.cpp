#include "save/full_state_header.h"
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static std::vector<std::string> logs;
void log_msg(const char* fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    logs.push_back(buf);
    fprintf(stderr, "%s\n", buf);
}

int main() {
    unsetenv(env::ODIN.name());
    unsetenv(env::ODIN_ONLY.name());
    for (bool legacy : {false, true}) for (unsigned mode : {0u, 1u, 2u, 3u}) {
        ss::FullStateHeader h{};
        memcpy(h.magic, "NSMBUSAV", 8);
        h.version = 1;
        h.header_size = legacy ? ss::kLegacyHeaderSize : sizeof h;
        h.controller = mode;
        FILE* file = tmpfile();
        assert(file);
        assert(fwrite(&h, h.header_size, 1, file) == 1);
        fputc(0x42, file);
        rewind(file);
        ss::FullStateHeader loaded{};
        std::string why;
        assert(ss::read_full_state_header(file, loaded, why) == (legacy || mode <= 3));
        if (legacy || mode <= 2) {
            assert(loaded.controller == (legacy ? 0 : mode));
            assert(fgetc(file) == 0x42);
            bool pro = true;
            pro = false;
            pro = ss::restored_pro_controller(loaded.controller, pro);
            assert(pro == (!legacy && mode == 2));
            if (legacy) assert(ss::restored_pro_controller(loaded.controller, true));
        }
        fclose(file);
    }
    ss::FullStateHeader h{};
    memcpy(h.magic, "NSMBUSAV", 8);
    h.header_size = sizeof h;
    FILE* file = tmpfile();
    fwrite(&h, ss::kLegacyHeaderSize, 1, file);
    rewind(file);
    std::string why;
    assert(!ss::read_full_state_header(file, h, why));
    fclose(file);
    {
        auto write_header = [](ss::FullStateHeader in, size_t n) {
            FILE* f = tmpfile();
            assert(f);
            assert(fwrite(&in, n, 1, f) == 1);
            fputc(0x42, f);
            rewind(f);
            return f;
        };
        setenv(env::ODIN.name(), "1", 1);
        logs.clear();
        ss::FullStateHeader in{};
        memcpy(in.magic, "NSMBUSAV", 8);
        in.version = 1;
        in.header_size = ss::kLegacyHeaderSize;
        in.controller = 2;
        FILE* f = write_header(in, ss::kLegacyHeaderSize);
        ss::FullStateHeader loaded{};
        std::string reason;
        assert(ss::read_full_state_header(f, loaded, reason) && loaded.controller == 0 && reason.empty());
        assert(fgetc(f) == 0x42);
        fclose(f);
        in.header_size = sizeof in;
        in.controller = 2;
        f = write_header(in, sizeof in);
        assert(ss::read_full_state_header(f, loaded, reason) && loaded.controller == 2 && reason.empty());
        assert(fgetc(f) == 0x42);
        fclose(f);
        f = write_header(in, ss::kLegacyHeaderSize);
        assert(!ss::read_full_state_header(f, loaded, reason) && reason == "truncated save state header");
        fclose(f);
        memcpy(in.magic, "BADSTATE", 8);
        in.header_size = ss::kLegacyHeaderSize;
        f = write_header(in, ss::kLegacyHeaderSize);
        assert(!ss::read_full_state_header(f, loaded, reason) && reason == "not a save state");
        fclose(f);
        memcpy(in.magic, "NSMBUSAV", 8);
        in.header_size = 50;
        f = write_header(in, ss::kLegacyHeaderSize);
        assert(!ss::read_full_state_header(f, loaded, reason) && reason == "saved by another version");
        fclose(f);
        in.header_size = sizeof in;
        in.controller = 4;
        f = write_header(in, sizeof in);
        assert(!ss::read_full_state_header(f, loaded, reason) && reason == "invalid controller mode");
        assert(fgetc(f) == 0x42);
        fclose(f);
        assert(logs.empty());
        unsetenv(env::ODIN.name());
        setenv(env::ODIN_ONLY.name(), "1", 1);
        env::odin_only_fallback_count() = 0;
        logs.clear();
        in.controller = 2;
        f = write_header(in, sizeof in);
        assert(ss::read_full_state_header(f, loaded, reason) && loaded.controller == 2);
        fclose(f);
#if NSMBU_HAS_ODIN
        assert(!logs.empty());
        for (const std::string& line : logs)
            assert(line.compare(0, 12, "[odin] ONLY ") == 0);
        assert(env::odin_only_fallback_count() == 0);
#else
        assert(logs.empty());
#endif
        unsetenv(env::ODIN_ONLY.name());
    }
    const int modes[] = {-1, 0, 1, 2, 3, 4};
    bool saved[12];
    int n = 0;
    for (int mode : modes)
        for (int current = 0; current < 2; current++)
            saved[n++] = ss::restored_pro_controller(mode, current);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    n = 0;
    for (int mode : modes)
        for (int current = 0; current < 2; current++)
            assert(ss::restored_pro_controller(mode, current) == saved[n++]);
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(ss::restored_pro_controller(2, false));
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    const char* saved_label[6];
    for (int i = 0; i < 6; i++)
        saved_label[i] = ss::controller_label(modes[i]);
    setenv(env::ODIN.name(), "1", 1);
    logs.clear();
    for (int i = 0; i < 6; i++)
        assert(!strcmp(ss::controller_label(modes[i]), saved_label[i]));
    assert(logs.empty());
    unsetenv(env::ODIN.name());
    setenv(env::ODIN_ONLY.name(), "1", 1);
    env::odin_only_fallback_count() = 0;
    logs.clear();
    assert(!strcmp(ss::controller_label(2), "Pro Controller"));
#if NSMBU_HAS_ODIN
    assert(!logs.empty());
    for (const std::string& line : logs)
        assert(line.compare(0, 12, "[odin] ONLY ") == 0);
    assert(env::odin_only_fallback_count() == 0);
#else
    assert(logs.empty());
#endif
    unsetenv(env::ODIN_ONLY.name());
    puts("legacy/new full-state headers, controller round trip and truncation pass");
}
