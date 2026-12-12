#include "platform/wayland_policy.h"
#include <cassert>
int main() {
    assert(!wayland_policy::disable_nvidia_explicit_sync(false, false));
    assert(!wayland_policy::disable_nvidia_explicit_sync(false, true));
    assert(wayland_policy::disable_nvidia_explicit_sync(true, false));
    assert(!wayland_policy::disable_nvidia_explicit_sync(true, true));
    return 0;
}
