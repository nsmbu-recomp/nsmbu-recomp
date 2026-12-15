#pragma once

namespace install_paths {

// Sets config::game_dir and config::save_dir from NSMBU_GAME_DIR / NSMBU_SAVE_DIR,
// install.json next to the installed binary, then repo-style game/ layout defaults.
void bootstrap();

}  // namespace install_paths