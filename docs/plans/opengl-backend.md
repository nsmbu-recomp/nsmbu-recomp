# An OpenGL graphics backend

An OpenGL backend is a third renderer for a Windows or Linux machine whose driver has OpenGL 4.5 and no usable Vulkan 1.1 device.
Vulkan stays the desktop renderer.
Metal stays the renderer on Apple platforms.
The guest shader printer already writes an OpenGL dialect beside the Vulkan dialect.
The OpenGL backend adds a context, programs, textures, and a clip-space choice that matches the OpenGL dialect.

The supported desktop floor is Vulkan 1.1.
A player with a Vulkan 1.1 device already sees the game picture.
Build the OpenGL backend for a GL 4.5 driver that cannot start the Vulkan device.
A second implementation of the same GX2 calls is the other reason to build the OpenGL backend.

## The host already selects one renderer

`render::Backend` in `runtime/src/gfx/renderer.h` is the table GX2 calls.
`render::Api` has `Metal` and `Vulkan`.
`render::choose` reads `--renderer`, `NSMBU_RENDERER_RUNTIME`, and the saved Graphics choice.
`select_decompiler_api` in `runtime/src/gx2/decompiler_glue.cpp` builds a `VulkanRenderer` or a `MetalRenderer`.
The new renderer is `g_renderer`.
The Latte decompiler reads `g_renderer->GetType()`.

`CMakeLists.txt` accepts `NSMBU_RENDERER` values `BOTH`, `METAL`, and `VULKAN`.
Windows and Linux default to `VULKAN`.
An OpenGL build adds `OPENGL` to the `NSMBU_RENDERER` list.
The same build adds `OpenGL` to `render::Api`.

`api_name`, `api_key`, and `parse` name the new value.
`api_name` returns `Metal` for every value other than `Vulkan`.
The default on Windows and Linux stays Vulkan.
`--renderer=opengl` selects the OpenGL backend when the executable includes the OpenGL backend.

## The shader text already has an OpenGL side

`LatteDecompiler_emitGLSLShader` in `vendor/cemu` writes `#version 430`.
The same string contains `#ifdef VULKAN` and an `#else` side.
`compile_stage` in `runtime/src/gfx/vulkan/shaders.cpp` calls glslang with Vulkan rules and `EShMsgVulkanRules`.
The Vulkan rules define `VULKAN`.
The game keeps the Vulkan side.

The `#else` side is the OpenGL dialect.
The OpenGL side uses `layout(binding = …)` with one binding index.
`gl_VertexID` keeps the OpenGL name.
The Vulkan side uses `layout(set = …, binding = …)`.
The Vulkan side renames `gl_VertexIndex` to `gl_VertexID`.

`LatteDecompilerOutput_t` stores `resourceMappingGL` and `uniformOffsetsGL` beside the Vulkan maps.
`decompile` in `shaders.cpp` keeps `resourceMappingVK` and `uniformOffsetsVK`.
An OpenGL program bind uses the GL map.

`ENABLE_VULKAN` lets `cemu_latte` emit the GLSL.
`vendor/cemu/Cafe/HW/Latte/Renderer/Renderer.h` still lists `RendererAPI::OpenGL`.
The Renderer directory contains Vulkan headers and Metal headers.
Cemu kept the dialect in the printer.
The OpenGL renderer is gone from `vendor/cemu`.

Host shaders in `runtime/src/gfx/vulkan` use `#version 450` with a Vulkan set and binding.
The host shaders cover present, overlay, depth copy, stencil copy, and BC decode.
Each host shader needs an OpenGL copy.
The guest printer emits the guest shaders.

## Clip space on the OpenGL side is the old Cemu rule

Latte writes depth in the range 0 to 1.
The window origin is the top left.
Vulkan clip space matches the Latte depth range.

The Vulkan `SET_POSITION` macro copies `gl_Position` when `DX_CLIP_SPACE_DEF` is set.
When `DX_CLIP_SPACE_DEF` is clear, the macro writes `(gl_Position.z + gl_Position.w) / 2.0` into `z`.
The OpenGL `#else` macro always copies `gl_Position`.
The OpenGL macro leaves `z` unchanged.

The OpenGL macro matches a context whose clip volume is the classic GL volume.
`glClipControl(GL_UPPER_LEFT, GL_ZERO_TO_ONE)` makes an OpenGL 4.5 context match Latte.
With `glClipControl`, `SET_POSITION` must use the Vulkan rule.
Ship the current `#else` text only with the classic clip volume.
The first slice uses `glClipControl` and the Vulkan position rule on the OpenGL side.

`GET_FRAGCOORD` differs in `LatteDecompilerEmitGLSLHeader.hpp`.
The OpenGL uniform is `vec2 uf_fragCoordScale`.
The Vulkan uniform is `vec4 uf_fragCoordScale`.
`pack_uniforms` writes the Vulkan offsets.
The OpenGL upload writes `uniformOffsetsGL`.

`glClipControl` arrives in OpenGL 4.5.
An older context needs a flipped viewport and a different position macro.
Leave the second clip path out of the first slice.

## AMD vertex fetch

`LatteGPUState.glVendor` in `vendor/cemu/cemu_shim.h` defaults to `GLVENDOR_APPLE`.
The GLSL attribute decoder reads `.zw` for a two-byte attribute at offset 2 when the vendor is AMD and the renderer is OpenGL.
Any other vendor reads `.xy`.
Set `glVendor` from `GL_VENDOR` before the first translate.
The AMD fetch path stays off while `glVendor` stays `GLVENDOR_APPLE`.

## The Vulkan sources stay on Vulkan

`wc -l runtime/src/gfx/vulkan/*.cpp` reports 14,485 lines in 23 files.
The long files are `draw.cpp` (3,296), `backend.cpp` (3,282), `surfaces.cpp` (2,235), and `shaders.cpp` (1,361).
The four long files create pipelines, descriptor sets, render passes, and swapchains.
OpenGL has programs, texture units, framebuffer objects, and one context.
`wc -l runtime/src/gfx/metal/*.mm` reports 8,737 lines in 13 files.
Metal shows the size of a second renderer that already sits on the same host table.

The SPIR-V cache `shadercache/vulkan-shaders/spirv.bin` stays a Vulkan file.
An OpenGL cache stores program binaries from `GL_ARB_get_program_binary`.
The cache key is the GLSL hash, the driver, and the GPU.
A program binary loads only on the driver that wrote the binary.

## One context on the render thread

The SDL host creates windows with `SDL_WINDOW_VULKAN`.
`SDL_WINDOW_VULKAN` is the graphics flag on the SDL windows.
An OpenGL window uses `SDL_WINDOW_OPENGL` and a core 4.5 context.
Each SDL window takes one of the two flags.
The OpenGL backend creates the TV window and the GamePad window.
The two windows share one context.

The context stays current on the render thread.
`glFenceSync` is the submission fence.
Vulkan records frame N+1 while the GPU draws frame N when `NSMBU_VK_ASYNC_PRESENT` is on.
The first OpenGL slice calls `glFinish` in `swap`.
Add the fence after a dumped frame matches the Vulkan dump.

Metal still waits in `GX2DrawDone`.
The first OpenGL slice can wait in `GX2DrawDone` too.

## The backend table is the contract

GX2 already calls `render::*`.
Guest code stays unchanged.
The new `Backend` fills the same function pointers as `vulkan_backend` in `runtime/src/gfx/vulkan/backend_table.cpp`.

The draw group is `draw`, `clear_color`, `clear_depth_stencil`, `copy_surface`, `copy_to_scan`, `swap`, and `repeat_present`.
The sync group is `guest_flush`, `wait_idle`, `write_back`, `invalidate`, `peek_z`, and `ss_reset`.
The picture group is `set_frame_aspect`, `target_aspect_factors`, `set_tv_format`, `res_scale`, `aniso`, `fxaa`, and `feature_available`.
Captures use `request_tv_dump` and `request_capture`.
`kFeatureShaderHeadStart` stays false on OpenGL.
`kFeatureShaderHeadStart` stays false on Vulkan.

## Work both renderers can share

The Latte decompiler and the fetch shader stay one printer.
`LatteAddrLib` still computes the tiled guest address.
The CPU detile in `surfaces.cpp` can feed `glTexSubImage2D`.
Aspect and the picture box stay host math.

The shader linkage key and the variant key hash GLSL and register state.
A Cemu graphic pack still replaces the GLSL text.
`mods::cemu::compatible_shader_interface` compares two SPIR-V modules.
An OpenGL pack check compares the GL program inputs.

## The context is desktop OpenGL 4.5

The guest shader text requires the features below.

- `#version 430`
- `GL_ARB_separate_shader_objects`
- `GL_ARB_texture_gather`
- `layout(binding)` on uniforms and textures
- `glClipControl` from OpenGL 4.5

Link one program from the vertex shader and the fragment shader.
`layout(location)` already matches across the two stages.
The attribute locations match between `resourceMappingGL` and `resourceMappingVK`.
The separate-shader extension stays in the shader text.
The first slice links one combined program.

BC1, BC2, and BC3 use S3TC when the context exposes S3TC.
BC4 and BC5 use RGTC when the context exposes RGTC.
The Vulkan compute fallback in `bc_shader.h` is a Vulkan compute shader.
A CPU decode covers the first slice.
GL 4.3 compute can host a later fallback.

GLES 3.1 is a different language.
Leave Android on Vulkan 1.1.
The root README requires Vulkan 1.1 on Android.

## Platforms

Windows and Linux use the SDL host.
The SDL host is the OpenGL target.
macOS keeps Metal and MoltenVK.
Apple marks OpenGL as deprecated.
iOS stays on Metal.
Android stays on Vulkan 1.1.

## Keep the current rejections

[vulkan.md](../developer/vulkan.md) rejects geometry shaders, transform feedback, and multisampled guest surfaces.
The translator returns an error when `VGT_GS_MODE` is set.
The OpenGL backend returns the same error.
HDR output is the Vulkan setting in [HDR output](../features/hdr.md).
The OpenGL swapchain stays 8-bit sRGB.

## Build it in this order

1. Add `OPENGL` to the `NSMBU_RENDERER` cache.
2. Add `OpenGL` to `render::Api`, `api_name`, `api_key`, and `parse`.
3. Define `ENABLE_OPENGL` on `cemu_latte`.
4. Build an `OpenGLRenderer` so `GetType()` returns `RendererAPI::OpenGL`.
5. Create an SDL core 4.5 context.
6. Clear the TV window.
7. Call `glClipControl(GL_UPPER_LEFT, GL_ZERO_TO_ONE)`.
8. Compile one guest shader with `VULKAN` left undefined.
9. Draw the program with the fetch attributes.
10. Upload one detiled `R8G8B8A8` texture with `glTexSubImage2D`.
11. Present one TV frame from the scan buffer.
12. Add depth and stencil.
13. When `glBlitFramebuffer` cannot blit the format, draw the depth copy through `gl_FragDepth`.
14. Open the GamePad window on the shared context.
15. Store program binaries under a new cache directory.
16. Replace `glFinish` in `swap` with `glFenceSync` after the frame matches.

## How to check it

`./build/vulkan/nsmbu --renderer-smoke` is the Vulkan check in [vulkan.md](../developer/vulkan.md).
The OpenGL smoke test checks uploads, clears, a triangle, presentation, and a depth copy.
A scripted course frame uses the loop in [automation.md](../developer/automation.md).
Compare the course frame with a Vulkan dump.
Use the same inputs and the same `NSMBU_EXIT_AT_FRAME` value.
A match on one course frame is the gate for the fence in step 16.
