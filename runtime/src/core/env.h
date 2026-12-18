#pragma once

#include <cstdlib>
#include <cstring>

namespace env {

struct Var {
    const char* key;
    const char* operator()() const { return std::getenv(key); }
    const char* name() const { return key; }
    bool present() const { return std::getenv(key) != nullptr; }
    bool on() const {
        const char* e = std::getenv(key);
        return e && *e && std::strcmp(e, "0") != 0;
    }
    bool enabled() const {
        const char* e = std::getenv(key);
        return e && std::atoi(e) != 0;
    }
    int integer_or(int fallback) const {
        const char* e = std::getenv(key);
        return e ? std::atoi(e) : fallback;
    }
    double real_or(double fallback) const {
        const char* e = std::getenv(key);
        return e ? std::atof(e) : fallback;
    }
    unsigned long long u64_or(unsigned long long fallback) const {
        const char* e = std::getenv(key);
        return e ? std::strtoull(e, nullptr, 10) : fallback;
    }
    unsigned long ul_or(unsigned long fallback, int base) const {
        const char* e = std::getenv(key);
        return e ? std::strtoul(e, nullptr, base) : fallback;
    }
};

const char* expand_path(const char* path);
const char* path(const Var& var);

enum class Kind : unsigned char { Flag, Value };

enum class Group : unsigned char {
    Session,
    Display,
    Input,
    Audio,
    Interpolation,
    Saves,
    Capture,
    Shaders,
    Vulkan,
    Traces,
    Tests,
};

enum Tag : unsigned {
    Tag_none = 0,
    Tag_placed = 1u << 0,
    Tag_cpu = 1u << 1,
    Tag_quit = 1u << 2,
    Tag_debug = 1u << 3,
};

struct Row {
    const Var* var;
    Kind kind;
    Group group;
    const char* label;
    unsigned tags;
};

// id, name, kind, group, Debug label, tag.
// A flag has a label. A value has an empty label.
// The tag is none, placed, cpu, quit, or debug.
// placed: Settings already has this control, so Debug skips the row.
// debug: listed on Settings → Debug for the next start.
#define ENV_ROWS(M) \
    /* Session */ \
    M(SESSION, "NSMBU_SESSION", Value, Session, "", none) \
    M(USER_DIR, "NSMBU_USER_DIR", Value, Session, "", none) \
    M(GAME_DIR, "NSMBU_GAME_DIR", Value, Session, "", none) \
    M(SAVE_DIR, "NSMBU_SAVE_DIR", Value, Session, "", none) \
    M(LOG_FILE, "NSMBU_LOG_FILE", Value, Session, "", none) \
    M(LOG_SYNC, "NSMBU_LOG_SYNC", Flag, Session, "Write the log on the caller", none) \
    M(SETTINGS, "NSMBU_SETTINGS", Value, Session, "", none) \
    M(DISPLAY_SETTINGS, "NSMBU_DISPLAY_SETTINGS", Value, Session, "", none) \
    M(MOD_MANAGER_DIR, "NSMBU_MOD_MANAGER_DIR", Value, Session, "", none) \
    M(LAUNCHER_MODS, "NSMBU_LAUNCHER_MODS", Value, Session, "", none) \
    M(QUIT_PROMPT, "NSMBU_QUIT_PROMPT", Value, Session, "", none) \
    M(LANGUAGE, "NSMBU_LANGUAGE", Value, Session, "", placed) \
    M(RTL, "NSMBU_RTL", Value, Session, "", none) \
    M(SWKBD_TEXT, "NSMBU_SWKBD_TEXT", Value, Session, "", none) \
    M(RENDERER_RUNTIME, "NSMBU_RENDERER_RUNTIME", Value, Session, "", placed) \
    M(RUN_IN_BACKGROUND, "NSMBU_RUN_IN_BACKGROUND", Value, Session, "", placed) \
    M(PERF_HINT, "NSMBU_PERF_HINT", Value, Session, "", none) \
    M(FAST_CORES, "NSMBU_FAST_CORES", Value, Session, "", none) \
    M(HEAT_GUARD, "NSMBU_HEAT_GUARD", Value, Session, "", placed) \
    M(NO_QOS, "NSMBU_NO_QOS", Flag, Session, "No quality of service", none) \
    M(NO_SCHED, "NSMBU_NO_SCHED", Flag, Session, "No thread scheduler", none) \
    M(PROFILE, "NSMBU_PROFILE", Value, Session, "", none) \
    /* Display */ \
    M(FULLSCREEN, "NSMBU_FULLSCREEN", Value, Display, "", placed) \
    M(HIDDEN_WINDOWS, "NSMBU_HIDDEN_WINDOWS", Flag, Display, "Hide the windows", none) \
    M(DISPLAY_HZ, "NSMBU_DISPLAY_HZ", Value, Display, "", none) \
    M(SIM_SCREEN, "NSMBU_SIM_SCREEN", Value, Display, "", none) \
    M(VIEW_BUTTON, "NSMBU_VIEW_BUTTON", Value, Display, "", none) \
    M(TOUCH_CONTROLS, "NSMBU_TOUCH_CONTROLS", Value, Display, "", none) \
    M(NO_GAMEPAD, "NSMBU_NO_GAMEPAD", Flag, Display, "No GamePad window", debug) \
    M(DRC_AUTO, "NSMBU_DRC_AUTO", Value, Display, "", none) \
    M(DRC_AUTO_LOG, "NSMBU_DRC_AUTO_LOG", Flag, Display, "Log the GamePad auto mode", none) \
    M(DRC_MODE, "NSMBU_DRC_MODE", Value, Display, "", placed) \
    M(DRC_PAUSE, "NSMBU_DRC_PAUSE", Value, Display, "", none) \
    M(DRC_PIP, "NSMBU_DRC_PIP", Value, Display, "", placed) \
    M(ASPECT, "NSMBU_ASPECT", Value, Display, "", placed) \
    M(ASPECT_STRETCH, "NSMBU_ASPECT_STRETCH", Value, Display, "", placed) \
    M(ASPECT_AT, "NSMBU_ASPECT_AT", Value, Display, "", none) \
    M(ASPECT_LOG, "NSMBU_ASPECT_LOG", Flag, Display, "Log aspect changes", none) \
    M(ASPECT_TRACE_FRAME, "NSMBU_ASPECT_TRACE_FRAME", Value, Display, "", none) \
    M(RES_SCALE, "NSMBU_RES_SCALE", Value, Display, "", placed) \
    M(RES_SCALE_AT, "NSMBU_RES_SCALE_AT", Value, Display, "", none) \
    M(SHADOW_SCALE, "NSMBU_SHADOW_SCALE", Value, Display, "", none) \
    M(SCALE_FILTER, "NSMBU_SCALE_FILTER", Value, Display, "", placed) \
    M(ANISO, "NSMBU_ANISO", Flag, Display, "Anisotropic filtering", placed) \
    M(FXAA, "NSMBU_FXAA", Flag, Display, "FXAA", placed) \
    M(FXAA_HUD, "NSMBU_FXAA_HUD", Flag, Display, "Smooth the HUD with FXAA", none) \
    M(OUTPUT_DITHER, "NSMBU_OUTPUT_DITHER", Value, Display, "Output dither at present; 0 disables", none) \
    M(SHARPEN, "NSMBU_SHARPEN", Value, Display, "", placed) \
    M(VIBRANCE, "NSMBU_VIBRANCE", Value, Display, "", placed) \
    M(AVOID_FASTEST_CORES, "NSMBU_AVOID_FASTEST_CORES", Flag, Display, "Keep off the fastest cores", placed) \
    M(UNCAPPED, "NSMBU_UNCAPPED", Flag, Display, "Fast forward", placed) \
    M(COLLISION_VIEWER, "NSMBU_COLLISION_VIEWER", Flag, Display, "Collision viewer", placed) \
    /* Input */ \
    M(NO_HOST_INPUT, "NSMBU_NO_HOST_INPUT", Flag, Input, "No host input", none) \
    M(NO_CONTROLLERS, "NSMBU_NO_CONTROLLERS", Flag, Input, "No controllers", none) \
    M(ANDROID_KEYBOARD, "NSMBU_ANDROID_KEYBOARD", Flag, Input, "Android keyboard", debug) \
    M(PRO_CONTROLLER, "NSMBU_PRO_CONTROLLER", Value, Input, "", placed) \
    M(CONTROLS_HOVER, "NSMBU_CONTROLS_HOVER", Value, Input, "", none) \
    M(CONTROLS_SELFTEST, "NSMBU_CONTROLS_SELFTEST", Flag, Input, "Controls self-test", none) \
    M(CONTROLS_SNAPSHOT, "NSMBU_CONTROLS_SNAPSHOT", Value, Input, "", none) \
    M(CONTROLS_SNAPSHOT_AT, "NSMBU_CONTROLS_SNAPSHOT_AT", Value, Input, "", none) \
    M(SHOW_CONTROLS, "NSMBU_SHOW_CONTROLS", Flag, Input, "Show the controls window", debug) \
    M(PRESS, "NSMBU_PRESS", Value, Input, "", none) \
    M(KEYS, "NSMBU_KEYS", Value, Input, "", none) \
    M(STICK, "NSMBU_STICK", Value, Input, "", none) \
    M(RSTICK, "NSMBU_RSTICK", Value, Input, "", none) \
    M(LOG_BUTTONS, "NSMBU_LOG_BUTTONS", Flag, Input, "Log buttons", none) \
    M(RECORD_INPUT, "NSMBU_RECORD_INPUT", Value, Input, "", none) \
    M(RECORD_COURSE, "NSMBU_RECORD_COURSE", Value, Input, "", none) \
    M(REPLAY_INPUT, "NSMBU_REPLAY_INPUT", Value, Input, "", none) \
    M(REPLAY_EXIT, "NSMBU_REPLAY_EXIT", Value, Input, "", none) \
    M(REPLAY_TRACE, "NSMBU_REPLAY_TRACE", Flag, Input, "Trace the replay", none) \
    M(GYRO, "NSMBU_GYRO", Value, Input, "", placed) \
    M(GYRO_LOG, "NSMBU_GYRO_LOG", Flag, Input, "Log gyro", none) \
    M(RUMBLE, "NSMBU_RUMBLE", Value, Input, "", placed) \
    M(RUMBLE_LOG, "NSMBU_RUMBLE_LOG", Flag, Input, "Log rumble", none) \
    M(LOG_RUMBLE, "NSMBU_LOG_RUMBLE", Flag, Input, "Log rumble calls", none) \
    M(PHONE_RUMBLE, "NSMBU_PHONE_RUMBLE", Value, Input, "", placed) \
    M(PAD_TRACE, "NSMBU_PAD_TRACE", Value, Input, "", none) \
    /* Audio */ \
    M(NO_AUDIO, "NSMBU_NO_AUDIO", Flag, Audio, "No audio", placed) \
    M(AUDIO_DUMP, "NSMBU_AUDIO_DUMP", Value, Audio, "", none) \
    M(AUDIO_OUTPUT, "NSMBU_AUDIO_OUTPUT", Value, Audio, "", placed) \
    M(AUDIO_VOLUME, "NSMBU_AUDIO_VOLUME", Value, Audio, "", placed) \
    M(AX_STATS, "NSMBU_AX_STATS", Flag, Audio, "AX voice stats", none) \
    M(SOUND_TRACE, "NSMBU_SOUND_TRACE", Value, Audio, "", none) \
    M(VOICE_RATE, "NSMBU_VOICE_RATE", Flag, Audio, "Log the voice rate", none) \
    M(HOOK_CHECK, "NSMBU_HOOK_CHECK", Flag, Audio, "Check audio hooks", none) \
    M(AX_LINEAR, "NSMBU_AX_LINEAR", Flag, Audio, "Straight-line audio", none) \
    /* Interpolation */ \
    M(INTERP, "NSMBU_INTERP", Value, Interpolation, "", placed) \
    M(INTERP_AT_STEP, "NSMBU_INTERP_AT_STEP", Value, Interpolation, "", none) \
    M(INTERP_CAM_TRACE, "NSMBU_INTERP_CAM_TRACE", Value, Interpolation, "", none) \
    M(INTERP_GRASS_TRACE, "NSMBU_INTERP_GRASS_TRACE", Value, Interpolation, "", none) \
    M(INTERP_CUT, "NSMBU_INTERP_CUT", Value, Interpolation, "", none) \
    M(INTERP_FPS, "NSMBU_INTERP_FPS", Value, Interpolation, "", placed) \
    M(INTERP_MODEL_TRACE, "NSMBU_INTERP_MODEL_TRACE", Value, Interpolation, "", none) \
    M(INTERP_NO_REPEAT, "NSMBU_INTERP_NO_REPEAT", Flag, Interpolation, "No repeated interpolation frames", none) \
    M(INTERP_PACED, "NSMBU_INTERP_PACED", Value, Interpolation, "", none) \
    M(INTERP_PASS_STATS, "NSMBU_INTERP_PASS_STATS", Flag, Interpolation, "Interpolation pass stats", none) \
    M(INTERP_EVEN_PACING, "NSMBU_INTERP_EVEN_PACING", Value, Interpolation, "", none) \
    M(TRACE_INPUT_PHASE, "NSMBU_TRACE_INPUT_PHASE", Value, Interpolation, "", none) \
    /* Saves */ \
    M(STATE_DEBUG, "NSMBU_STATE_DEBUG", Flag, Saves, "Save state debug", debug) \
    M(STATE_DIR, "NSMBU_STATE_DIR", Value, Saves, "", none) \
    M(STATE_DUMP, "NSMBU_STATE_DUMP", Value, Saves, "", none) \
    M(STATE_LOAD_AT, "NSMBU_STATE_LOAD_AT", Value, Saves, "", none) \
    M(STATE_RESIDENT_OFF, "NSMBU_STATE_RESIDENT_OFF", Flag, Saves, "Keep save states out of RAM", debug) \
    M(STATE_SAVE_AT, "NSMBU_STATE_SAVE_AT", Value, Saves, "", none) \
    M(STATE_STAGE_ADDR, "NSMBU_STATE_STAGE_ADDR", Value, Saves, "", none) \
    M(FULL_SAVE_STATES, "NSMBU_FULL_SAVE_STATES", Value, Saves, "", placed) \
    M(PORTABLE_LOAD, "NSMBU_PORTABLE_LOAD", Value, Saves, "", none) \
    M(PORTABLE_LOAD_AT, "NSMBU_PORTABLE_LOAD_AT", Value, Saves, "", none) \
    M(PORTABLE_SAVE_AT, "NSMBU_PORTABLE_SAVE_AT", Value, Saves, "", none) \
    M(CRASH_RECOVERY, "NSMBU_CRASH_RECOVERY", Value, Saves, "", placed) \
    M(CRASH_RECOVERY_INTERVAL, "NSMBU_CRASH_RECOVERY_INTERVAL", Value, Saves, "", none) \
    M(REPLAY, "NSMBU_REPLAY", Value, Saves, "", none) \
    M(REPLAY_AT, "NSMBU_REPLAY_AT", Value, Saves, "", none) \
    /* Capture */ \
    M(SCREENSHOT_DIR, "NSMBU_SCREENSHOT_DIR", Value, Capture, "", none) \
    M(SCREENSHOT_GAMEPAD, "NSMBU_SCREENSHOT_GAMEPAD", Flag, Capture, "Screenshot the GamePad", placed) \
    M(CAPTURE, "NSMBU_CAPTURE", Value, Capture, "", none) \
    M(CAPTURE_PATH, "NSMBU_CAPTURE_PATH", Value, Capture, "", none) \
    M(PRESENT_CAPTURE_FRAME, "NSMBU_PRESENT_CAPTURE_FRAME", Value, Capture, "", none) \
    M(PRESENT_CAPTURE_PATH, "NSMBU_PRESENT_CAPTURE_PATH", Value, Capture, "", none) \
    M(DUMP_FRAMES, "NSMBU_DUMP_FRAMES", Value, Capture, "", none) \
    M(DUMP_TITLE, "NSMBU_DUMP_TITLE", Value, Capture, "", none) \
    M(DUMP_LOAD_FRAMES, "NSMBU_DUMP_LOAD_FRAMES", Value, Capture, "", none) \
    M(DUMP_PRESENT, "NSMBU_DUMP_PRESENT", Flag, Capture, "Dump the presented picture", debug) \
    M(EXIT_AT_FRAME, "NSMBU_EXIT_AT_FRAME", Value, Capture, "", quit) \
    /* Shaders */ \
    M(SHADER_CACHE, "NSMBU_SHADER_CACHE", Value, Shaders, "", none) \
    M(STRICT_MUL, "NSMBU_STRICT_MUL", Value, Shaders, "", none) \
    M(SYNC_GPU, "NSMBU_SYNC_GPU", Flag, Shaders, "Sync the GPU", none) \
    M(SYNC_SHADERS, "NSMBU_SYNC_SHADERS", Flag, Shaders, "Sync shader compiles", none) \
    M(SYNC_STATS, "NSMBU_SYNC_STATS", Flag, Shaders, "Sync stats", none) \
    M(COPYDBG, "NSMBU_COPYDBG", Flag, Shaders, "Log graphics copies", none) \
    M(NO_RT_MIPS, "NSMBU_NO_RT_MIPS", Flag, Shaders, "No render-target mipmaps", none) \
    M(CLOUD69_PROBE_PS, "NSMBU_CLOUD69_PROBE_PS", Value, Shaders, "", none) \
    M(CLOUD69_PROBE_HASH, "NSMBU_CLOUD69_PROBE_HASH", Value, Shaders, "", none) \
    M(CLOUD69_DISABLE, "NSMBU_CLOUD69_DISABLE", Value, Shaders, "", none) \
    M(CLOUD69_FLAT_RGB, "NSMBU_CLOUD69_FLAT_RGB", Value, Shaders, "", none) \
    M(CLOUD69_BLUR_MODE, "NSMBU_CLOUD69_BLUR_MODE", Value, Shaders, "", none) \
    M(CLOUD69_BIAS_MUL, "NSMBU_CLOUD69_BIAS_MUL", Value, Shaders, "", none) \
    M(CLOUD69_TAP, "NSMBU_CLOUD69_TAP", Value, Shaders, "", none) \
    M(CLOUD69_DUMP, "NSMBU_CLOUD69_DUMP", Value, Shaders, "", none) \
    M(CLOUD69_SHOW, "NSMBU_CLOUD69_SHOW", Value, Shaders, "", none) \
    M(HEADSTART, "NSMBU_HEADSTART", Value, Shaders, "", none) \
    M(SHADER_RECORD, "NSMBU_SHADER_RECORD", Value, Shaders, "", none) \
    M(MTL_SHADER_KEY_VERIFY, "NSMBU_MTL_SHADER_KEY_VERIFY", Flag, Shaders, "Verify Metal shader keys", none) \
    M(MTL_WIDE_SHADER_KEYS, "NSMBU_MTL_WIDE_SHADER_KEYS", Flag, Shaders, "Wide Metal shader keys", none) \
    M(SHADER_WARM, "NSMBU_SHADER_WARM", Flag, Shaders, "Warm shaders", none) \
    M(MSL_NONCE, "NSMBU_MSL_NONCE", Value, Shaders, "", none) \
    M(BG_COMPILES, "NSMBU_BG_COMPILES", Value, Shaders, "", none) \
    M(COMPILE_WAIT_MS, "NSMBU_COMPILE_WAIT_MS", Value, Shaders, "", none) \
    M(BG_SHADERS, "NSMBU_BG_SHADERS", Value, Shaders, "", none) \
    M(BG_SHADER_WAIT_MS, "NSMBU_BG_SHADER_WAIT_MS", Value, Shaders, "", none) \
    M(NO_CHUNK, "NSMBU_NO_CHUNK", Flag, Shaders, "No shader chunks", none) \
    M(NO_UV_SNAP, "NSMBU_NO_UV_SNAP", Flag, Shaders, "No UV snap", none) \
    M(SNAPSHOT, "NSMBU_SNAPSHOT", Flag, Shaders, "Snapshot shaders", none) \
    M(VB_SNAPSHOT, "NSMBU_VB_SNAPSHOT", Value, Shaders, "", none) \
    M(DUMP_SHADERS, "NSMBU_DUMP_SHADERS", Flag, Shaders, "Dump shaders", none) \
    M(DUMP_DRAWS, "NSMBU_DUMP_DRAWS", Value, Shaders, "", none) \
    M(DUMP_PS, "NSMBU_DUMP_PS", Value, Shaders, "", none) \
    M(LOG_FRAME, "NSMBU_LOG_FRAME", Value, Shaders, "", none) \
    M(LOG_INVALIDATE, "NSMBU_LOG_INVALIDATE", Flag, Shaders, "Log invalidation", none) \
    M(LOG_RESCALE, "NSMBU_LOG_RESCALE", Flag, Shaders, "Log rescale", none) \
    M(LOG_TEXCHECK, "NSMBU_LOG_TEXCHECK", Flag, Shaders, "Log texture checks", none) \
    M(LOG_TITLE, "NSMBU_LOG_TITLE", Flag, Shaders, "Log the window title", none) \
    M(LOG_VSYNC, "NSMBU_LOG_VSYNC", Flag, Shaders, "Log vsync", none) \
    M(LOG_SLOW_SWAP, "NSMBU_LOG_SLOW_SWAP", Value, Shaders, "", none) \
    M(LOG_LONGWAIT, "NSMBU_LOG_LONGWAIT", Flag, Shaders, "Log long waits", none) \
    M(GX2_DELAY_COPY, "NSMBU_GX2_DELAY_COPY", Value, Shaders, "", none) \
    M(NO_RENDER_THREAD, "NSMBU_NO_RENDER_THREAD", Flag, Shaders, "No render thread", none) \
    M(VSYNC_PRECISE, "NSMBU_VSYNC_PRECISE", Value, Shaders, "", none) \
    M(VSYNC_SPIN_US, "NSMBU_VSYNC_SPIN_US", Value, Shaders, "", none) \
    M(DECODE_CHECK, "NSMBU_DECODE_CHECK", Flag, Shaders, "Check texture decode", none) \
    M(UPLOAD_PROFILE, "NSMBU_UPLOAD_PROFILE", Flag, Shaders, "Profile uploads", none) \
    /* Vulkan */ \
    M(VK_ATTACHMENT_VIEW_USAGE, "NSMBU_VK_ATTACHMENT_VIEW_USAGE", Value, Vulkan, "", none) \
    M(VK_ASYNC_PRESENT, "NSMBU_VK_ASYNC_PRESENT", Value, Vulkan, "", none) \
    M(VK_BATCH_RUNS, "NSMBU_VK_BATCH_RUNS", Value, Vulkan, "", none) \
    M(VK_BC_TIMING, "NSMBU_VK_BC_TIMING", Flag, Vulkan, "Time BC decode", none) \
    M(VK_BC_VERIFY, "NSMBU_VK_BC_VERIFY", Flag, Vulkan, "Verify BC decode", none) \
    M(VK_BUFFER_CACHE, "NSMBU_VK_BUFFER_CACHE", Value, Vulkan, "", none) \
    M(VK_BUFFER_CACHE_HINTS, "NSMBU_VK_BUFFER_CACHE_HINTS", Value, Vulkan, "", none) \
    M(VK_BUFFER_CACHE_LOG, "NSMBU_VK_BUFFER_CACHE_LOG", Flag, Vulkan, "Log the buffer cache", none) \
    M(VK_BUFFER_CACHE_MB, "NSMBU_VK_BUFFER_CACHE_MB", Value, Vulkan, "", none) \
    M(VK_BUFFER_CACHE_VERIFY, "NSMBU_VK_BUFFER_CACHE_VERIFY", Flag, Vulkan, "Verify the buffer cache", none) \
    M(VK_CPU_ONLY_STATS, "NSMBU_VK_CPU_ONLY_STATS", Flag, Vulkan, "CPU-only stats", none) \
    M(VK_DEPTH_COPY, "NSMBU_VK_DEPTH_COPY", Value, Vulkan, "", none) \
    M(VK_DESCRIPTOR_RANKS, "NSMBU_VK_DESCRIPTOR_RANKS", Flag, Vulkan, "Rank descriptors", cpu) \
    M(VK_DRAW_BATCH, "NSMBU_VK_DRAW_BATCH", Value, Vulkan, "", none) \
    M(VK_DRAW_BATCH_CAP, "NSMBU_VK_DRAW_BATCH_CAP", Value, Vulkan, "", none) \
    M(VK_FEEDBACK_ALLOC_LOG, "NSMBU_VK_FEEDBACK_ALLOC_LOG", Flag, Vulkan, "Log feedback allocation", none) \
    M(VK_FEEDBACK_STATS, "NSMBU_VK_FEEDBACK_STATS", Flag, Vulkan, "Feedback stats", none) \
    M(VK_FETCH_MEMO, "NSMBU_VK_FETCH_MEMO", Flag, Vulkan, "Remember fetch shaders", cpu) \
    M(VK_FORCE_API, "NSMBU_VK_FORCE_API", Value, Vulkan, "", none) \
    M(VK_FORCE_BC_DECODE, "NSMBU_VK_FORCE_BC_DECODE", Flag, Vulkan, "Force BC decode", none) \
    M(VK_FORCE_DEPTH_CLAMP_EMULATION, "NSMBU_VK_FORCE_DEPTH_CLAMP_EMULATION", Flag, Vulkan, "Force depth clamp emulation", none) \
    M(VK_FORCE_INIT_FAIL, "NSMBU_VK_FORCE_INIT_FAIL", Flag, Vulkan, "Force Vulkan init to fail", quit) \
    M(VK_FORCE_RENDERPASS, "NSMBU_VK_FORCE_RENDERPASS", Value, Vulkan, "", none) \
    M(VK_FUSE_SMALL_REGS, "NSMBU_VK_FUSE_SMALL_REGS", Value, Vulkan, "", none) \
    M(VK_GPU, "NSMBU_VK_GPU", Value, Vulkan, "", placed) \
    M(VK_GPU_PASS_TIMESTAMPS, "NSMBU_VK_GPU_PASS_TIMESTAMPS", Flag, Vulkan, "GPU pass timestamps", none) \
    M(VK_GPU_TIMESTAMPS, "NSMBU_VK_GPU_TIMESTAMPS", Flag, Vulkan, "GPU timestamps", none) \
    M(VK_HIDE_EXTENSIONS, "NSMBU_VK_HIDE_EXTENSIONS", Value, Vulkan, "", none) \
    M(VK_INDEX_RUNS, "NSMBU_VK_INDEX_RUNS", Value, Vulkan, "", none) \
    M(VK_LAZY_DRAW_DONE, "NSMBU_VK_LAZY_DRAW_DONE", Value, Vulkan, "", none) \
    M(VK_NARROW_BARRIERS, "NSMBU_VK_NARROW_BARRIERS", Value, Vulkan, "", none) \
    M(VK_PASS_SUBSET, "NSMBU_VK_PASS_SUBSET", Value, Vulkan, "", none) \
    M(VK_PIPELINE_CACHE, "NSMBU_VK_PIPELINE_CACHE", Value, Vulkan, "", none) \
    M(VK_PIPELINE_LOOKASIDE, "NSMBU_VK_PIPELINE_LOOKASIDE", Flag, Vulkan, "Pipeline lookaside", cpu) \
    M(VK_PRESENT_MODE, "NSMBU_VK_PRESENT_MODE", Value, Vulkan, "", placed) \
    M(VK_PRESENT_TRIM, "NSMBU_VK_PRESENT_TRIM", Value, Vulkan, "", none) \
    M(VK_READY_FLIP_PARK, "NSMBU_VK_READY_FLIP_PARK", Value, Vulkan, "", none) \
    M(VK_READY_FLIP_WAIT, "NSMBU_VK_READY_FLIP_WAIT", Value, Vulkan, "", none) \
    M(VK_REUSE_FEEDBACK_IMAGES, "NSMBU_VK_REUSE_FEEDBACK_IMAGES", Flag, Vulkan, "Reuse feedback images", cpu) \
    M(VK_REUSE_UNIFORM_SNAPSHOTS, "NSMBU_VK_REUSE_UNIFORM_SNAPSHOTS", Flag, Vulkan, "Reuse uniform snapshots", cpu) \
    M(VK_REUSE_VERTEX_SNAPSHOTS, "NSMBU_VK_REUSE_VERTEX_SNAPSHOTS", Flag, Vulkan, "Reuse vertex snapshots", cpu) \
    M(VK_SAMPLER_MEMO, "NSMBU_VK_SAMPLER_MEMO", Flag, Vulkan, "Remember samplers", cpu) \
    M(VK_SHADER_ADDRESS_MEMO, "NSMBU_VK_SHADER_ADDRESS_MEMO", Flag, Vulkan, "Remember shader addresses", cpu) \
    M(VK_SHADER_CACHE, "NSMBU_VK_SHADER_CACHE", Value, Vulkan, "", none) \
    M(VK_SHADER_KEY_DIRTY, "NSMBU_VK_SHADER_KEY_DIRTY", Flag, Vulkan, "Mark shader keys dirty", cpu) \
    M(VK_SHADER_KEY_VERIFY, "NSMBU_VK_SHADER_KEY_VERIFY", Value, Vulkan, "", none) \
    M(VK_SHADER_STATE_MEMO, "NSMBU_VK_SHADER_STATE_MEMO", Flag, Vulkan, "Remember shader state", cpu) \
    M(VK_SKIP_REDUNDANT_BINDS, "NSMBU_VK_SKIP_REDUNDANT_BINDS", Flag, Vulkan, "Skip redundant binds", cpu) \
    M(VK_SKIP_VERTEX_BINDS, "NSMBU_VK_SKIP_VERTEX_BINDS", Flag, Vulkan, "Skip vertex binds", cpu) \
    M(VK_SPARSE_HASH_ENTRIES, "NSMBU_VK_SPARSE_HASH_ENTRIES", Value, Vulkan, "", none) \
    M(VK_SPARSE_HASH_MEMO, "NSMBU_VK_SPARSE_HASH_MEMO", Flag, Vulkan, "Remember sparse hashes", cpu) \
    M(VK_SPECIALIZE_INDICES, "NSMBU_VK_SPECIALIZE_INDICES", Flag, Vulkan, "Specialize index shaders", cpu) \
    M(VK_STATS, "NSMBU_VK_STATS", Flag, Vulkan, "Vulkan stats", none) \
    M(VK_SYNC_NEGATIVE_CONTROL, "NSMBU_VK_SYNC_NEGATIVE_CONTROL", Flag, Vulkan, "Sync negative control", none) \
    M(VK_UNCAPPED, "NSMBU_VK_UNCAPPED", Flag, Vulkan, "Vulkan fast forward", none) \
    M(VK_UPLOAD_READS, "NSMBU_VK_UPLOAD_READS", Value, Vulkan, "", none) \
    M(VK_VALIDATION, "NSMBU_VK_VALIDATION", Flag, Vulkan, "Vulkan validation", debug) \
    M(VK_VERTEX_COPY_WINDOW, "NSMBU_VK_VERTEX_COPY_WINDOW", Flag, Vulkan, "Vertex copy window", none) \
    M(VK_VERTEX_HISTORY_PROBE, "NSMBU_VK_VERTEX_HISTORY_PROBE", Flag, Vulkan, "Probe vertex history", none) \
    M(VK_VERTEX_HISTORY_REUSE, "NSMBU_VK_VERTEX_HISTORY_REUSE", Flag, Vulkan, "Reuse vertex history", cpu) \
    M(VK_VERTEX_WINDOW_STATS, "NSMBU_VK_VERTEX_WINDOW_STATS", Flag, Vulkan, "Vertex window stats", none) \
    /* Traces */ \
    M(DECOMP, "NSMBU_DECOMP", Value, Traces, "", none) \
    M(DECOMP_FUNCS, "NSMBU_DECOMP_FUNCS", Value, Traces, "", none) \
    M(DECOMP_EXCLUDE, "NSMBU_DECOMP_EXCLUDE", Value, Traces, "", none) \
    M(TRACE_FUNCS, "NSMBU_TRACE_FUNCS", Flag, Traces, "Trace functions", none) \
    M(TRACE_MSG, "NSMBU_TRACE_MSG", Flag, Traces, "Trace messages", none) \
    M(TRACE_PS, "NSMBU_TRACE_PS", Value, Traces, "", none) \
    M(TRACE_SWAP, "NSMBU_TRACE_SWAP", Value, Traces, "", none) \
    M(TRACE_VOICE, "NSMBU_TRACE_VOICE", Value, Traces, "", none) \
    M(TRACE_VPAD, "NSMBU_TRACE_VPAD", Value, Traces, "", none) \
    M(WATCH, "NSMBU_WATCH", Value, Traces, "", none) \
    M(WATCH_DUMP, "NSMBU_WATCH_DUMP", Value, Traces, "", none) \
    M(WATCH_EXPR, "NSMBU_WATCH_EXPR", Value, Traces, "", none) \
    M(WATCH_IF, "NSMBU_WATCH_IF", Value, Traces, "", none) \
    M(WATCH_LIMIT, "NSMBU_WATCH_LIMIT", Value, Traces, "", none) \
    M(WATCH_MEM, "NSMBU_WATCH_MEM", Value, Traces, "", none) \
    M(WATCH_R3, "NSMBU_WATCH_R3", Value, Traces, "", none) \
    M(NAN_PROBE, "NSMBU_NAN_PROBE", Flag, Traces, "NaN probe", none) \
    M(PROBE_MODEL, "NSMBU_PROBE_MODEL", Value, Traces, "", none) \
    M(THREAD_DUMP, "NSMBU_THREAD_DUMP", Value, Traces, "", none) \
    M(TICK_STATS, "NSMBU_TICK_STATS", Flag, Traces, "Tick stats", none) \
    M(SCHED_STATS, "NSMBU_SCHED_STATS", Value, Traces, "", none) \
    M(RTL_TRACE, "NSMBU_RTL_TRACE", Flag, Traces, "Trace right-to-left text", none) \
    /* Tests */ \
    M(TEST_ALIGN_SCENE, "NSMBU_TEST_ALIGN_SCENE", Value, Tests, "", none) \
    M(TEST_BATCH_CHUNK, "NSMBU_TEST_BATCH_CHUNK", Value, Tests, "", none) \
    M(TEST_CAPTURE_LOAD_COUNTER, "NSMBU_TEST_CAPTURE_LOAD_COUNTER", Value, Tests, "", none) \
    M(TEST_CAPTURE_LOAD_STEP, "NSMBU_TEST_CAPTURE_LOAD_STEP", Value, Tests, "", none) \
    M(TEST_CEMU_TRACE, "NSMBU_TEST_CEMU_TRACE", Flag, Tests, "Cemu trace", none) \
    M(TEST_CLOSE_TV_AT, "NSMBU_TEST_CLOSE_TV_AT", Value, Tests, "", none) \
    M(TEST_CONTENT_TRACE, "NSMBU_TEST_CONTENT_TRACE", Flag, Tests, "Trace content reads", none) \
    M(TEST_CRASH_AT, "NSMBU_TEST_CRASH_AT", Value, Tests, "", quit) \
    M(TEST_DEBUG, "NSMBU_TEST_DEBUG", Flag, Tests, "Test debug", none) \
    M(TEST_DRC_KEY, "NSMBU_TEST_DRC_KEY", Value, Tests, "", none) \
    M(TEST_DRC_MODE, "NSMBU_TEST_DRC_MODE", Value, Tests, "", none) \
    M(TEST_END, "NSMBU_TEST_END", Value, Tests, "", none) \
    M(TEST_FAIL_COMPILES, "NSMBU_TEST_FAIL_COMPILES", Value, Tests, "", none) \
    M(TEST_COMPILE_CRASH, "NSMBU_TEST_COMPILE_CRASH", Value, Tests, "", none) \
    M(TEST_FIXED_SEED, "NSMBU_TEST_FIXED_SEED", Flag, Tests, "Fixed test seed", none) \
    M(TEST_FULLSCREEN_KEY, "NSMBU_TEST_FULLSCREEN_KEY", Value, Tests, "", none) \
    M(TEST_GYRO, "NSMBU_TEST_GYRO", Value, Tests, "", none) \
    M(TEST_HOST_CRASH, "NSMBU_TEST_HOST_CRASH", Flag, Tests, "Crash in the host", quit) \
    M(TEST_LOAD, "NSMBU_TEST_LOAD", Value, Tests, "", none) \
    M(TEST_LOAD_STORY, "NSMBU_TEST_LOAD_STORY", Value, Tests, "", none) \
    M(TEST_MODE, "NSMBU_TEST_MODE", Value, Tests, "", none) \
    M(TEST_MODES, "NSMBU_TEST_MODES", Value, Tests, "", none) \
    M(TEST_MOD_ENABLE, "NSMBU_TEST_MOD_ENABLE", Value, Tests, "", none) \
    M(TEST_ORIGIN, "NSMBU_TEST_ORIGIN", Value, Tests, "", none) \
    M(TEST_OVERLAY, "NSMBU_TEST_OVERLAY", Value, Tests, "", none) \
    M(TEST_PAD, "NSMBU_TEST_PAD", Value, Tests, "", none) \
    M(TEST_POST_KEYS, "NSMBU_TEST_POST_KEYS", Value, Tests, "", none) \
    M(TEST_PRESENT_MODE, "NSMBU_TEST_PRESENT_MODE", Value, Tests, "", none) \
    M(TEST_PRESS, "NSMBU_TEST_PRESS", Value, Tests, "", none) \
    M(TEST_QUIT_ANSWER, "NSMBU_TEST_QUIT_ANSWER", Value, Tests, "", none) \
    M(TEST_RENDERER_SWITCH, "NSMBU_TEST_RENDERER_SWITCH", Value, Tests, "", none) \
    M(TEST_RSTICK, "NSMBU_TEST_RSTICK", Value, Tests, "", none) \
    M(TEST_SAVE, "NSMBU_TEST_SAVE", Value, Tests, "", none) \
    M(TEST_SCREENSHOT, "NSMBU_TEST_SCREENSHOT", Value, Tests, "", none) \
    M(TEST_STATUS_TRACE, "NSMBU_TEST_STATUS_TRACE", Value, Tests, "", none) \
    M(TEST_STICK, "NSMBU_TEST_STICK", Value, Tests, "", none) \
    M(TEST_TOUCH, "NSMBU_TEST_TOUCH", Value, Tests, "", none) \
    M(TEST_TRIM, "NSMBU_TEST_TRIM", Flag, Tests, "Force full memory trims", none) \
    M(VK_GPU_FAILED, "NSMBU_VK_GPU_FAILED", Value, Vulkan, "", none) \
    M(TEST_GPU_SURFACE_LOSS, "NSMBU_TEST_GPU_SURFACE_LOSS", Value, Tests, "", none)

#define ENV_DECL(id, lit, kind, group, label, tag) inline const Var id{lit};
ENV_ROWS(ENV_DECL)
#undef ENV_DECL

#define ENV_PLUS(id, lit, kind, group, label, tag) +1
inline constexpr int catalog_count = 0 ENV_ROWS(ENV_PLUS);
#undef ENV_PLUS

static_assert(static_cast<unsigned>(Group::Tests) == 10, "group order");

inline constexpr int vulkan_cpu_path_count = 15;
extern const Var vulkan_cpu_paths[vulkan_cpu_path_count];

const Row* catalog();
const char* group_label(Group group);
inline bool debug_catalog_row(const Row& row, bool show_test_env) {
    if (row.group == Group::Tests) return show_test_env;
    return (row.tags & Tag_debug) != 0;
}
bool launch_locked(int index);
void set(const Var& var, const char* value);
void unset(const Var& var);
void apply_saved();
void store_saved(const char* key, const char* value);

}

#ifndef ENV_KEEP_ROWS
#undef ENV_ROWS
#endif
