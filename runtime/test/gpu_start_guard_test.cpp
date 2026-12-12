// gfx/vulkan/gpu_start_guard.h: a chosen GPU that cannot show the picture gets one new
// surface, then the automatic choice. No start repeats a failing choice.
#include "gfx/vulkan/gpu_start_guard.h"
#include <cassert>
using namespace gfxvk::gpu_guard;
int main() {
    auto p = plan_start({"uuid:nv", "", "", ""});
    assert(p.use == "uuid:nv" && !p.resetSetting && !p.clearFailed && !p.clearStarting && p.notice.empty());
    p = plan_start({"", "", "", ""});
    assert(p.use.empty() && !p.resetSetting && p.notice.empty());

    p = plan_start({"", "", "uuid:nv", "uuid:nv"});
    assert(p.use.empty() && !p.resetSetting && p.clearFailed && p.notice == kNotice);
    p = plan_start({"", "", "", ""});
    assert(p.notice.empty() && !p.clearFailed);

    p = plan_start({"uuid:nv", "", "", "uuid:nv"});
    assert(p.use.empty() && p.resetSetting && p.notice == kNotice);
    p = plan_start({"uuid:amd", "", "", "uuid:nv"});
    assert(p.use == "uuid:amd" && !p.resetSetting && p.notice.empty());

    p = plan_start({"uuid:nv", "uuid:nv", "", ""});
    assert(p.use.empty() && p.resetSetting && p.clearStarting && p.notice == kNoticeUnfinished);
    p = plan_start({"uuid:amd", "uuid:nv", "", ""});
    assert(p.use == "uuid:amd" && !p.resetSetting && p.clearStarting && p.notice.empty());
    p = plan_start({"", "uuid:nv", "", ""});
    assert(p.use.empty() && !p.resetSetting && p.clearStarting && p.notice.empty());

    FirstPicture g;
    assert(on_failure(g, 0, true, 0) == FailureAction::Report);
    g.armed = true;
    assert(on_failure(g, 0, false, 0) == FailureAction::Report);
    assert(on_failure(g, 0, true, 1) == FailureAction::Report);
    assert(on_failure(g, 0, true, 0) == FailureAction::Retry);
    assert(on_failure(g, 1, true, 0) == FailureAction::Retry);
    assert(on_failure(g, 0, true, 0) == FailureAction::FallBack && g.fallingBack);
    assert(on_failure(g, 0, true, 0) == FailureAction::Wait);
    assert(on_failure(g, 1, false, 5) == FailureAction::Wait);
    FirstPicture h;
    h.armed = true;
    assert(on_failure(h, 7, true, 0) == FailureAction::Retry && h.retried[0]);
    return 0;
}
