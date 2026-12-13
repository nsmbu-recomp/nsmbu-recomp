#pragma once

#include <cstdint>

struct LatteFetchShader;

namespace gfxvk {
struct Surface;
namespace vk { struct Shader; }

// NSMBU_SHADER_RECORD: remember each translated program and each new pipeline.
// The file has program bytes. It stays on this computer.
void note_translated_shader(const vk::Shader* self, const uint32_t* regs, bool vertex,
                            const LatteFetchShader* fetch, const vk::Shader* linked);
void note_new_pipeline(const uint32_t* regs, const vk::Shader* vs, const vk::Shader* ps,
                       const LatteFetchShader* fetch, uint32_t topology,
                       Surface* const* colors, const Surface* depth);
void save_shader_capture();

// NSMBU_SHADER_WARM plus NSMBU_HEADSTART: translate the head start and create its pipelines
// before the boot scene is counted.
void replay_shader_headstart();

void compile_recorded_pipeline(const uint32_t* regs, vk::Shader* vs, vk::Shader* ps,
                               LatteFetchShader* fetch, uint32_t topology,
                               Surface** colors, Surface* depth);
}
