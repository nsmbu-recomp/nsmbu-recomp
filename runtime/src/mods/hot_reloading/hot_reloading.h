#pragma once

#include <string>

namespace mods::hot_reloading {

// Phase 2b in-place soft reload: rebind the live course archive from
// course_res_pack/<pack>.szs, reload changed tileset and actor archives,
// reparse course bins, destroy non-player actors, rebuild Bg from the new
// bgdat layers, and respawn MapActors. Keeps CourseTask / AreaTask.
bool soft_reload_inplace(std::string& err);
void service_reload();
void service_hard_reload();
void cancel();

}
