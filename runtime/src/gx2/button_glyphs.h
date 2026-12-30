#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace button_glyphs {

constexpr int kGlyphSize = 50;

int action_for_icon(const char* name);
int action_for_font_glyph(int glyph);

std::string prompt_text(int action);
void paint_prompt(int action, int size, std::vector<uint8_t>& rgba);
void overlay_prompt(int action, int w, int h, std::vector<uint8_t>& rgba);

bool load_catalog(const std::string& game_dir);
int catalog_icon_count();
int catalog_action_for_hash(uint64_t tiled_hash);

uint64_t hash_bytes(const uint8_t* data, size_t n);

void on_texture(uint32_t tex_addr);
void refresh();

}
