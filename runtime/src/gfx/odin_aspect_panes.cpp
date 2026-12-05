#include "gfx/aspect_panes.h"

#include "core/odin_log.h"

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void aspect_pane_fill(const uint8_t* name, int n, bool leaf, float x, float y, float w, float h, bool* out);
#endif

namespace aspect::panes {

bool odin_take_fill(std::string_view name, bool leaf, float x, float y, float w, float h, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("fill");
    if (!out)
        return false;
    const auto* bytes = reinterpret_cast<const uint8_t*>(name.data());
    aspect_pane_fill(name.empty() ? nullptr : bytes, int(name.size()), leaf, x, y, w, h, out);
    return true;
#else
    (void)name;
    (void)leaf;
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)out;
    return false;
#endif
}

void odin_compare_fill(std::string_view name, bool leaf, float x, float y, float w, float h, bool cxx) {
#if NSMBU_HAS_ODIN
    bool odin = false;
    const auto* bytes = reinterpret_cast<const uint8_t*>(name.data());
    aspect_pane_fill(name.empty() ? nullptr : bytes, int(name.size()), leaf, x, y, w, h, &odin);
    if (cxx != odin)
        log_msg("[odin] DIFFER fill field=fill cpp=%d odin=%d", int(cxx), int(odin));
#else
    (void)name;
    (void)leaf;
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)cxx;
#endif
}

}  // namespace aspect::panes
