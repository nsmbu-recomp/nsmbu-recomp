#include "core/env.h"

#include "core/odin_log.h"

#include <string>

#if defined(_WIN32)
#include <stdlib.h>
#endif

namespace env {

bool odin_take_expand_path(const char* path, const char* home, char* out, size_t cap, int* mode);
void odin_compare_expand_path(const char* path, const char* home, const char* cxx);

const char* expand_home() {
    const char* home = nullptr;
#if defined(_WIN32)
    home = getenv("USERPROFILE");
    if (!home) home = getenv("HOME");
#else
    home = getenv("HOME");
#endif
    if (!home) home = ".";
    return home;
}

const char* expand_path_cxx(const char* path) {
    if (!path || !path[0]) return path;
    if (path[0] != '~') return path;
    if (path[1] && path[1] != '/') return path;
    const char* home = expand_home();
    static thread_local std::string out;
    out = path[1] == '/' ? std::string(home) + (path + 1) : home;
    return out.c_str();
}

const char* expand_path(const char* path) {
    const char* home = expand_home();
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        char buf[4096];
        int mode = 0;
        if (odin_take_expand_path(path, home, buf, sizeof buf, &mode)) {
            if (mode == 0)
                return path;
            static thread_local std::string odin;
            odin = buf;
            return odin.c_str();
        }
    }
    env::odin_only_note_fallback();
    const char* cxx = expand_path_cxx(path);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_expand_path(path, home, cxx);
    return cxx;
}

const char* path(const Var& var) {
    const char* e = var();
    return expand_path_cxx(e);
}

const Var vulkan_cpu_paths[vulkan_cpu_path_count] = {
    VK_REUSE_UNIFORM_SNAPSHOTS,
    VK_REUSE_FEEDBACK_IMAGES,
    VK_SKIP_REDUNDANT_BINDS,
    VK_DESCRIPTOR_RANKS,
    VK_PIPELINE_LOOKASIDE,
    VK_SHADER_ADDRESS_MEMO,
    VK_FETCH_MEMO,
    VK_SPECIALIZE_INDICES,
    VK_SHADER_STATE_MEMO,
    VK_SKIP_VERTEX_BINDS,
    VK_SAMPLER_MEMO,
    VK_SPARSE_HASH_MEMO,
    VK_SHADER_KEY_DIRTY,
    VK_REUSE_VERTEX_SNAPSHOTS,
    VK_VERTEX_HISTORY_REUSE
};

void unset(const Var& var) {
#if defined(_WIN32)
    _putenv_s(var.name(), "");
#else
    unsetenv(var.name());
#endif
}

}
