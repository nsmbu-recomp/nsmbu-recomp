#pragma once

#include <cstdint>

struct LatteFetchShader;

namespace gfxvk {
struct Surface;
namespace vk { struct Shader; }

void note_translated_shader(const vk::Shader* self, const uint32_t* regs, bool vertex,
                            const LatteFetchShader* fetch, const vk::Shader* linked);
void note_new_pipeline(const uint32_t* regs, const vk::Shader* vs, const vk::Shader* ps,
                       const LatteFetchShader* fetch, uint32_t topology,
                       Surface* const* colors, const Surface* depth);
void save_shader_capture();

void replay_shader_headstart();
void log_shader_precompile_inventory();

void compile_recorded_pipeline(const uint32_t* regs, vk::Shader* vs, vk::Shader* ps,
                               LatteFetchShader* fetch, uint32_t topology,
                               Surface** colors, Surface* depth);
}
