# Off for the normal debug build and for release. `just odin` turns it on.
option(NSMBU_WITH_ODIN "Link the Odin host into this build" OFF)
find_program(NSMBU_ODIN_COMPILER odin)
if(NSMBU_WITH_ODIN)
  if(NOT NSMBU_ODIN_COMPILER)
    message(FATAL_ERROR "NSMBU_WITH_ODIN is ON and odin is not on PATH")
  endif()
  set(NSMBU_HAS_ODIN 1)
else()
  set(NSMBU_HAS_ODIN 0)
endif()

set(NSMBU_ODIN_HOST_A "${CMAKE_BINARY_DIR}/generated/libodin_host.a")
if(NSMBU_HAS_ODIN)
  file(GLOB NSMBU_ODIN_HOST_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/runtime/odin/host/*.odin")
  add_custom_command(
    OUTPUT "${NSMBU_ODIN_HOST_A}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/generated"
    COMMAND "${CMAKE_COMMAND}" -E rm -f "${NSMBU_ODIN_HOST_A}"
    COMMAND "${NSMBU_ODIN_COMPILER}" build "${CMAKE_SOURCE_DIR}/runtime/odin/host"
            -build-mode:static -no-entry-point
            -out:${NSMBU_ODIN_HOST_A}
    DEPENDS ${NSMBU_ODIN_HOST_SOURCES}
    COMMENT "Odin host"
    VERBATIM)
  add_custom_target(nsmbu_odin_host_build DEPENDS "${NSMBU_ODIN_HOST_A}")
  add_library(nsmbu_odin_host STATIC IMPORTED GLOBAL)
  set_target_properties(nsmbu_odin_host PROPERTIES IMPORTED_LOCATION "${NSMBU_ODIN_HOST_A}")
  add_dependencies(nsmbu_odin_host nsmbu_odin_host_build)
endif()

function(nsmbu_whole_archive_host target)
  if(NOT NSMBU_HAS_ODIN)
    return()
  endif()
  add_dependencies(${target} nsmbu_odin_host_build)
  if(APPLE)
    target_link_libraries(${target} PRIVATE "-Wl,-force_load,$<TARGET_FILE:nsmbu_odin_host>")
  elseif(MSVC)
    target_link_libraries(${target} PRIVATE "-WHOLEARCHIVE:$<TARGET_FILE:nsmbu_odin_host>")
  else()
    target_link_libraries(${target} PRIVATE
      "-Wl,--whole-archive" "$<TARGET_FILE:nsmbu_odin_host>" "-Wl,--no-whole-archive")
  endif()
  target_link_libraries(${target} PRIVATE Threads::Threads)
endfunction()

function(nsmbu_link_odin_unit target cpp)
  target_sources(${target} PRIVATE "${cpp}")
  target_compile_definitions(${target} PRIVATE NSMBU_HAS_ODIN=${NSMBU_HAS_ODIN})
  nsmbu_whole_archive_host(${target})
endfunction()

function(nsmbu_link_odin_color_seed target)
  nsmbu_link_odin_unit(${target} "${CMAKE_SOURCE_DIR}/runtime/src/gfx/odin_color_seed.cpp")
endfunction()

function(nsmbu_link_odin_host target)
  target_compile_definitions(${target} PRIVATE NSMBU_HAS_ODIN=${NSMBU_HAS_ODIN})
  target_sources(${target} PRIVATE
    "${CMAKE_SOURCE_DIR}/runtime/src/gfx/odin_color_seed.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/gfx/odin_msl_depth.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/platform/odin_heat_guard.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/gfx/odin_picture_box.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/gfx/odin_aspect_panes.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/gfx/odin_aspect_ui.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/gfx/odin_bg_scroll.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/overlay/odin_quit_prompt.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/text/odin_game_languages.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/core/odin_window_title.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/text/odin_rtl_text.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/overlay/odin_mobile_ui.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/core/odin_env.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/gfx/odin_bg_shaders.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/overlay/odin_game_font.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/save/odin_save_preview.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/crash/odin_report_header.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/hooks/odin_register_class.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/test/odin_script_frame.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/platform/odin_phone_rumble.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/platform/odin_android_controller.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/overlay/odin_controller_shortcuts.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/overlay/odin_gamepad_nav.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/overlay/odin_perf_average.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/crash/odin_crash_redact.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/odin_perf_metrics.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/input/odin_rumble.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/mods/odin_shader_interface.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/platform/odin_touch_buttons.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/save/odin_full_state.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/core/odin_guest_addr.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/gfx/odin_res_presets.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/audio/odin_output.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/gfx/odin_aspect.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/hooks/odin_interp_pacing.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/hooks/odin_interp_joints.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/hooks/odin_interp_area.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/hooks/odin_interp_picture.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/hooks/odin_cannon_guard.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/hooks/odin_mii_draw.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/hooks/odin_map_menu.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/gfx/vulkan/odin_attachment_view.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/gfx/vulkan/odin_barrier_state.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/gfx/vulkan/odin_rendering_path.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/gfx/vulkan/odin_formats.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/gfx/vulkan/odin_pass_reuse.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/gfx/vulkan/odin_present_trim.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/gfx/vulkan/odin_batch_glsl.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/gfx/vulkan/odin_device_choice.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/gfx/vulkan/odin_bc_reference.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/gfx/vulkan/odin_shader_disk_cache.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/gfx/vulkan/odin_shader_present_gate.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/gfx/vulkan/odin_range_allocator.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/save/odin_portable_state.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/input/motion/odin_fusion.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/input/odin_input_map.cpp")
  nsmbu_whole_archive_host(${target})
endfunction()
