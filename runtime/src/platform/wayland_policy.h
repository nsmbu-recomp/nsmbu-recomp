#pragma once

namespace wayland_policy {
constexpr bool disable_nvidia_explicit_sync(bool wayland, bool user_override) {
    return wayland && !user_override;
}
}
