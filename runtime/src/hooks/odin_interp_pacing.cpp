#include "core/odin_log.h"
#include "hooks/interp_pacing.h"

#include <cmath>
#include <cstdint>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" float interp_lerp_f(float a, float b, float t);
extern "C" int16_t interp_lerp_s16(int16_t a, int16_t b, float t);
extern "C" uint8_t interp_lerp_u8(uint8_t a, uint8_t b, float t);
extern "C" void interp_slerp_weights(float cosang, float t, float* wa_out, float* wb_out);
extern "C" int interp_clamp_custom_fps(int f);
extern "C" int interp_valid_fps(int f);
extern "C" int interp_cap_fps(int fps, int hz, bool vsync);
extern "C" int64_t interp_clamp_dt_ns(int64_t dt_ns);
extern "C" float interp_blend_t(int64_t acc_ns);
extern "C" float interp_present_t(int logic_steps, float open_t);
extern "C" float interp_present_sample_t(bool logic_step, float hold_t);
extern "C" int interp_camera_shift(bool valid, bool cur_valid, uint64_t stored_step, uint64_t logic_steps, bool cut);
extern "C" int interp_logic_step_budget(int frames_queued, int max_steps);
extern "C" int interp_present_granule(int present_cap);
extern "C" bool interp_skip_extra_course_draw(bool hold, bool course_play, int frames_queued);
extern "C" bool interp_skip_settled_map_draw(bool previous_calc_was_hold, bool interpolating, bool course_play);
extern "C" int64_t interp_shed_slot_ns(int chosen_fps);
extern "C" int64_t interp_repeat_period_ns(bool course_play, int output_fps);
extern "C" int64_t interp_bunched_present_delay_ns(bool course_play, int output_fps, int64_t since_ns);
extern "C" bool interp_skip_bunched_present(bool course_play, int output_fps, int64_t since_ns);
extern "C" bool interp_collapse_duplicate_vsync(bool presented_since_wake, bool wake_valid, int64_t since_wake_ns);
extern "C" bool interp_yield_blocked_draw_lock(bool course_setup, int64_t wait_ns);
extern "C" int64_t interp_absorb_late_wake(int64_t last_ns, int64_t now_ns, int64_t period_ns);
extern "C" void interp_pace_present(int64_t now_ns, int64_t last_swap_ns, bool last_valid, int64_t period_ns,
                                    int64_t* sleep_out, int64_t* swap_out);
extern "C" void interp_align_swap(int64_t elapsed_ns, int64_t period_ns, int64_t offset_ns, int64_t* sleep_out,
                                int64_t* offset_out);
extern "C" void interp_advance_accumulator(int64_t acc_ns, int64_t dt_ns, bool interpolate, int max_steps,
                                           int* steps_out, float* t_out, int64_t* acc_out);
extern "C" bool interp_even_pacing_enabled(bool android, const char* env_value);
extern "C" int64_t interp_present_period_ns(int present_cap);
extern "C" int interp_pace_fps(int output, bool blend, bool fast_forward);
extern "C" bool interp_wants_holds(bool uncapped, bool shed, bool blend, bool unlocked, bool rate_on, int paced_fps);
extern "C" int64_t interp_keep_window(int64_t step, int64_t frame, bool one_frame);
extern "C" bool interp_wait_after_drop(bool one_frame);
extern "C" int64_t interp_one_frame_budget(int64_t step, int64_t frame);
extern "C" int64_t interp_logic_pass_elapsed(int64_t now, int64_t pass_start, int64_t step_start, int64_t logic_pass);
extern "C" int interp_skip_to(int phase, int n, int64_t elapsed, int64_t pass, int64_t budget);
extern "C" void interp_slot_step_start(int64_t now, int64_t slot, int64_t frame, int64_t step, bool wait, int64_t window,
                                       int64_t* start_out, int* how_out);
#endif

bool interp::pacing::odin_take_lerp_f(float a, float b, float t, float* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("lerp_f");
    *out = interp_lerp_f(a, b, t);
    return true;
#else
    (void)a;
    (void)b;
    (void)t;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_lerp_f(float a, float b, float t, float cxx) {
#if NSMBU_HAS_ODIN
    const float odin = interp_lerp_f(a, b, t);
    
#else
    (void)a;
    (void)b;
    (void)t;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_lerp_s16(int16_t a, int16_t b, float t, int16_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("lerp_s16");
    *out = interp_lerp_s16(a, b, t);
    return true;
#else
    (void)a;
    (void)b;
    (void)t;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_lerp_s16(int16_t a, int16_t b, float t, int16_t cxx) {
#if NSMBU_HAS_ODIN
    const int16_t odin = interp_lerp_s16(a, b, t);
    
#else
    (void)a;
    (void)b;
    (void)t;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_lerp_u8(uint8_t a, uint8_t b, float t, uint8_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("lerp_u8");
    *out = interp_lerp_u8(a, b, t);
    return true;
#else
    (void)a;
    (void)b;
    (void)t;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_lerp_u8(uint8_t a, uint8_t b, float t, uint8_t cxx) {
#if NSMBU_HAS_ODIN
    const uint8_t odin = interp_lerp_u8(a, b, t);
    
#else
    (void)a;
    (void)b;
    (void)t;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_slerp_weights(float cosang, float t, float* wa, float* wb) {
#if NSMBU_HAS_ODIN
    odin_only_log("slerp_weights");
    interp_slerp_weights(cosang, t, wa, wb);
    return true;
#else
    (void)cosang;
    (void)t;
    (void)wa;
    (void)wb;
    return false;
#endif
}

void interp::pacing::odin_compare_slerp_weights(float cosang, float t, float cxx_wa, float cxx_wb) {
#if NSMBU_HAS_ODIN
    float odin_wa = 0.f;
    float odin_wb = 0.f;
    interp_slerp_weights(cosang, t, &odin_wa, &odin_wb);
    
#else
    (void)cosang;
    (void)t;
    (void)cxx_wa;
    (void)cxx_wb;
#endif
}

bool interp::pacing::odin_take_clamp_custom_fps(int f, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("clamp_custom_fps");
    *out = interp_clamp_custom_fps(f);
    return true;
#else
    (void)f;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_clamp_custom_fps(int f, int cxx) {
#if NSMBU_HAS_ODIN
    const int odin = interp_clamp_custom_fps(f);
    
#else
    (void)f;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_valid_fps(int f, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("valid_fps");
    *out = interp_valid_fps(f);
    return true;
#else
    (void)f;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_valid_fps(int f, int cxx) {
#if NSMBU_HAS_ODIN
    const int odin = interp_valid_fps(f);
    
#else
    (void)f;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_cap_fps(int fps, int hz, bool vsync, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("cap_fps");
    *out = interp_cap_fps(fps, hz, vsync);
    return true;
#else
    (void)fps;
    (void)hz;
    (void)vsync;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_cap_fps(int fps, int hz, bool vsync, int cxx) {
#if NSMBU_HAS_ODIN
    const int odin = interp_cap_fps(fps, hz, vsync);
    
#else
    (void)fps;
    (void)hz;
    (void)vsync;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_clamp_dt_ns(int64_t dt_ns, int64_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("clamp_dt_ns");
    *out = interp_clamp_dt_ns(dt_ns);
    return true;
#else
    (void)dt_ns;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_clamp_dt_ns(int64_t dt_ns, int64_t cxx) {
#if NSMBU_HAS_ODIN
    const int64_t odin = interp_clamp_dt_ns(dt_ns);
    
#else
    (void)dt_ns;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_blend_t(int64_t acc_ns, float* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("blend_t");
    *out = interp_blend_t(acc_ns);
    return true;
#else
    (void)acc_ns;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_blend_t(int64_t acc_ns, float cxx) {
#if NSMBU_HAS_ODIN
    const float odin = interp_blend_t(acc_ns);
    
#else
    (void)acc_ns;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_present_t(int logic_steps, float open_t, float* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("present_t");
    *out = interp_present_t(logic_steps, open_t);
    return true;
#else
    (void)logic_steps;
    (void)open_t;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_present_t(int logic_steps, float open_t, float cxx) {
#if NSMBU_HAS_ODIN
    const float odin = interp_present_t(logic_steps, open_t);
    
#else
    (void)logic_steps;
    (void)open_t;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_present_sample_t(bool logic_step, float hold_t, float* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("present_sample_t");
    *out = interp_present_sample_t(logic_step, hold_t);
    return true;
#else
    (void)logic_step;
    (void)hold_t;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_present_sample_t(bool logic_step, float hold_t, float cxx) {
#if NSMBU_HAS_ODIN
    const float odin = interp_present_sample_t(logic_step, hold_t);
    
#else
    (void)logic_step;
    (void)hold_t;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_camera_shift(bool valid, bool cur_valid, uint64_t stored_step, uint64_t logic_steps,
                                            bool cut, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("camera_shift");
    *out = interp_camera_shift(valid, cur_valid, stored_step, logic_steps, cut);
    return true;
#else
    (void)valid;
    (void)cur_valid;
    (void)stored_step;
    (void)logic_steps;
    (void)cut;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_camera_shift(bool valid, bool cur_valid, uint64_t stored_step, uint64_t logic_steps,
                                               bool cut, int cxx) {
#if NSMBU_HAS_ODIN
    const int odin = interp_camera_shift(valid, cur_valid, stored_step, logic_steps, cut);
    
#else
    (void)valid;
    (void)cur_valid;
    (void)stored_step;
    (void)logic_steps;
    (void)cut;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_logic_step_budget(int frames_queued, int max_steps, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("logic_step_budget");
    *out = interp_logic_step_budget(frames_queued, max_steps);
    return true;
#else
    (void)frames_queued;
    (void)max_steps;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_logic_step_budget(int frames_queued, int max_steps, int cxx) {
#if NSMBU_HAS_ODIN
    const int odin = interp_logic_step_budget(frames_queued, max_steps);
    
#else
    (void)frames_queued;
    (void)max_steps;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_present_granule(int present_cap, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("present_granule");
    *out = interp_present_granule(present_cap);
    return true;
#else
    (void)present_cap;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_present_granule(int present_cap, int cxx) {
#if NSMBU_HAS_ODIN
    const int odin = interp_present_granule(present_cap);
    
#else
    (void)present_cap;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_skip_extra_course_draw(bool hold, bool course_play, int frames_queued, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("skip_extra_course_draw");
    *out = interp_skip_extra_course_draw(hold, course_play, frames_queued);
    return true;
#else
    (void)hold;
    (void)course_play;
    (void)frames_queued;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_skip_extra_course_draw(bool hold, bool course_play, int frames_queued, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = interp_skip_extra_course_draw(hold, course_play, frames_queued);
    
#else
    (void)hold;
    (void)course_play;
    (void)frames_queued;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_skip_settled_map_draw(bool previous_calc_was_hold, bool interpolating, bool course_play,
                                                     bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("skip_settled_map_draw");
    *out = interp_skip_settled_map_draw(previous_calc_was_hold, interpolating, course_play);
    return true;
#else
    (void)previous_calc_was_hold;
    (void)interpolating;
    (void)course_play;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_skip_settled_map_draw(bool previous_calc_was_hold, bool interpolating,
                                                        bool course_play, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = interp_skip_settled_map_draw(previous_calc_was_hold, interpolating, course_play);
    
#else
    (void)previous_calc_was_hold;
    (void)interpolating;
    (void)course_play;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_shed_slot_ns(int chosen_fps, int64_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("shed_slot_ns");
    *out = interp_shed_slot_ns(chosen_fps);
    return true;
#else
    (void)chosen_fps;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_shed_slot_ns(int chosen_fps, int64_t cxx) {
#if NSMBU_HAS_ODIN
    const int64_t odin = interp_shed_slot_ns(chosen_fps);
    
#else
    (void)chosen_fps;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_repeat_period_ns(bool course_play, int output_fps, int64_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("repeat_period_ns");
    *out = interp_repeat_period_ns(course_play, output_fps);
    return true;
#else
    (void)course_play;
    (void)output_fps;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_repeat_period_ns(bool course_play, int output_fps, int64_t cxx) {
#if NSMBU_HAS_ODIN
    const int64_t odin = interp_repeat_period_ns(course_play, output_fps);
    
#else
    (void)course_play;
    (void)output_fps;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_bunched_present_delay_ns(bool course_play, int output_fps, int64_t since_ns,
                                                        int64_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("bunched_present_delay_ns");
    *out = interp_bunched_present_delay_ns(course_play, output_fps, since_ns);
    return true;
#else
    (void)course_play;
    (void)output_fps;
    (void)since_ns;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_bunched_present_delay_ns(bool course_play, int output_fps, int64_t since_ns,
                                                          int64_t cxx) {
#if NSMBU_HAS_ODIN
    const int64_t odin = interp_bunched_present_delay_ns(course_play, output_fps, since_ns);
    
#else
    (void)course_play;
    (void)output_fps;
    (void)since_ns;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_skip_bunched_present(bool course_play, int output_fps, int64_t since_ns, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("skip_bunched_present");
    *out = interp_skip_bunched_present(course_play, output_fps, since_ns);
    return true;
#else
    (void)course_play;
    (void)output_fps;
    (void)since_ns;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_skip_bunched_present(bool course_play, int output_fps, int64_t since_ns, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = interp_skip_bunched_present(course_play, output_fps, since_ns);
    
#else
    (void)course_play;
    (void)output_fps;
    (void)since_ns;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_collapse_duplicate_vsync(bool presented_since_wake, bool wake_valid, int64_t since_wake_ns,
                                                         bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("collapse_duplicate_vsync");
    *out = interp_collapse_duplicate_vsync(presented_since_wake, wake_valid, since_wake_ns);
    return true;
#else
    (void)presented_since_wake;
    (void)wake_valid;
    (void)since_wake_ns;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_collapse_duplicate_vsync(bool presented_since_wake, bool wake_valid,
                                                            int64_t since_wake_ns, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = interp_collapse_duplicate_vsync(presented_since_wake, wake_valid, since_wake_ns);
    
#else
    (void)presented_since_wake;
    (void)wake_valid;
    (void)since_wake_ns;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_yield_blocked_draw_lock(bool course_setup, int64_t wait_ns, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("yield_blocked_draw_lock");
    *out = interp_yield_blocked_draw_lock(course_setup, wait_ns);
    return true;
#else
    (void)course_setup;
    (void)wait_ns;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_yield_blocked_draw_lock(bool course_setup, int64_t wait_ns, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = interp_yield_blocked_draw_lock(course_setup, wait_ns);
    
#else
    (void)course_setup;
    (void)wait_ns;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_absorb_late_wake(int64_t last_ns, int64_t now_ns, int64_t period_ns, int64_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("absorb_late_wake");
    *out = interp_absorb_late_wake(last_ns, now_ns, period_ns);
    return true;
#else
    (void)last_ns;
    (void)now_ns;
    (void)period_ns;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_absorb_late_wake(int64_t last_ns, int64_t now_ns, int64_t period_ns, int64_t cxx) {
#if NSMBU_HAS_ODIN
    const int64_t odin = interp_absorb_late_wake(last_ns, now_ns, period_ns);
    
#else
    (void)last_ns;
    (void)now_ns;
    (void)period_ns;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_pace_present(int64_t now_ns, int64_t last_swap_ns, bool last_valid, int64_t period_ns,
                                            int64_t* sleep_ns, int64_t* swap_ns) {
#if NSMBU_HAS_ODIN
    odin_only_log("pace_present");
    interp_pace_present(now_ns, last_swap_ns, last_valid, period_ns, sleep_ns, swap_ns);
    return true;
#else
    (void)now_ns;
    (void)last_swap_ns;
    (void)last_valid;
    (void)period_ns;
    (void)sleep_ns;
    (void)swap_ns;
    return false;
#endif
}

void interp::pacing::odin_compare_pace_present(int64_t now_ns, int64_t last_swap_ns, bool last_valid, int64_t period_ns,
                                               int64_t cxx_sleep, int64_t cxx_swap) {
#if NSMBU_HAS_ODIN
    int64_t odin_sleep = 0;
    int64_t odin_swap = 0;
    interp_pace_present(now_ns, last_swap_ns, last_valid, period_ns, &odin_sleep, &odin_swap);
    
#else
    (void)now_ns;
    (void)last_swap_ns;
    (void)last_valid;
    (void)period_ns;
    (void)cxx_sleep;
    (void)cxx_swap;
#endif
}

bool interp::pacing::odin_take_align_swap(int64_t elapsed_ns, int64_t period_ns, int64_t offset_ns, int64_t* sleep_ns,
                                          int64_t* offset_out) {
#if NSMBU_HAS_ODIN
    odin_only_log("align_swap");
    interp_align_swap(elapsed_ns, period_ns, offset_ns, sleep_ns, offset_out);
    return true;
#else
    (void)elapsed_ns;
    (void)period_ns;
    (void)offset_ns;
    (void)sleep_ns;
    (void)offset_out;
    return false;
#endif
}

void interp::pacing::odin_compare_align_swap(int64_t elapsed_ns, int64_t period_ns, int64_t offset_ns,
                                             int64_t cxx_sleep, int64_t cxx_offset) {
#if NSMBU_HAS_ODIN
    int64_t odin_sleep = 0;
    int64_t odin_offset = 0;
    interp_align_swap(elapsed_ns, period_ns, offset_ns, &odin_sleep, &odin_offset);
    
#else
    (void)elapsed_ns;
    (void)period_ns;
    (void)offset_ns;
    (void)cxx_sleep;
    (void)cxx_offset;
#endif
}

bool interp::pacing::odin_take_advance_accumulator(int64_t acc_ns, int64_t dt_ns, bool interpolate, int max_steps,
                                                   int* logic_steps, float* t, int64_t* acc_out) {
#if NSMBU_HAS_ODIN
    odin_only_log("advance_accumulator");
    interp_advance_accumulator(acc_ns, dt_ns, interpolate, max_steps, logic_steps, t, acc_out);
    return true;
#else
    (void)acc_ns;
    (void)dt_ns;
    (void)interpolate;
    (void)max_steps;
    (void)logic_steps;
    (void)t;
    (void)acc_out;
    return false;
#endif
}

void interp::pacing::odin_compare_advance_accumulator(int64_t acc_ns, int64_t dt_ns, bool interpolate, int max_steps,
                                                      int cxx_steps, float cxx_t, int64_t cxx_acc) {
#if NSMBU_HAS_ODIN
    int odin_steps = 0;
    float odin_t = 0.f;
    int64_t odin_acc = 0;
    interp_advance_accumulator(acc_ns, dt_ns, interpolate, max_steps, &odin_steps, &odin_t, &odin_acc);
    
#else
    (void)acc_ns;
    (void)dt_ns;
    (void)interpolate;
    (void)max_steps;
    (void)cxx_steps;
    (void)cxx_t;
    (void)cxx_acc;
#endif
}

bool interp::pacing::odin_take_even_pacing_enabled(bool android, const char* env_value, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("even_pacing_enabled");
    *out = interp_even_pacing_enabled(android, env_value);
    return true;
#else
    (void)android;
    (void)env_value;
    (void)out;
    return false;
#endif
}

bool interp::pacing::odin_take_present_period_ns(int present_cap, int64_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("present_period_ns");
    *out = interp_present_period_ns(present_cap);
    return true;
#else
    (void)present_cap;
    (void)out;
    return false;
#endif
}

bool interp::pacing::odin_take_pace_fps(int output, bool blend, bool fast_forward, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("pace_fps");
    *out = interp_pace_fps(output, blend, fast_forward);
    return true;
#else
    (void)output;
    (void)blend;
    (void)fast_forward;
    (void)out;
    return false;
#endif
}

bool interp::pacing::odin_take_wants_holds(bool uncapped, bool shed, bool blend, bool unlocked, bool rate_on,
                                           int paced_fps, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("wants_holds");
    *out = interp_wants_holds(uncapped, shed, blend, unlocked, rate_on, paced_fps);
    return true;
#else
    (void)uncapped;
    (void)shed;
    (void)blend;
    (void)unlocked;
    (void)rate_on;
    (void)paced_fps;
    (void)out;
    return false;
#endif
}

bool interp::pacing::odin_take_keep_window(int64_t step, int64_t frame, bool one_frame, int64_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("keep_window");
    *out = interp_keep_window(step, frame, one_frame);
    return true;
#else
    (void)step;
    (void)frame;
    (void)one_frame;
    (void)out;
    return false;
#endif
}

bool interp::pacing::odin_take_wait_after_drop(bool one_frame, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("wait_after_drop");
    *out = interp_wait_after_drop(one_frame);
    return true;
#else
    (void)one_frame;
    (void)out;
    return false;
#endif
}

bool interp::pacing::odin_take_one_frame_budget(int64_t step, int64_t frame, int64_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("one_frame_budget");
    *out = interp_one_frame_budget(step, frame);
    return true;
#else
    (void)step;
    (void)frame;
    (void)out;
    return false;
#endif
}

bool interp::pacing::odin_take_logic_pass_elapsed(int64_t now, int64_t pass_start, int64_t step_start,
                                                   int64_t logic_pass, int64_t* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("logic_pass_elapsed");
    *out = interp_logic_pass_elapsed(now, pass_start, step_start, logic_pass);
    return true;
#else
    (void)now;
    (void)pass_start;
    (void)step_start;
    (void)logic_pass;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_even_pacing_enabled(bool android, const char* env_value, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = interp_even_pacing_enabled(android, env_value);
    
#else
    (void)android;
    (void)env_value;
    (void)cxx;
#endif
}

void interp::pacing::odin_compare_present_period_ns(int present_cap, int64_t cxx) {
#if NSMBU_HAS_ODIN
    const int64_t odin = interp_present_period_ns(present_cap);
    
#else
    (void)present_cap;
    (void)cxx;
#endif
}

void interp::pacing::odin_compare_pace_fps(int output, bool blend, bool fast_forward, int cxx) {
#if NSMBU_HAS_ODIN
    const int odin = interp_pace_fps(output, blend, fast_forward);
    
#else
    (void)output;
    (void)blend;
    (void)fast_forward;
    (void)cxx;
#endif
}

void interp::pacing::odin_compare_wants_holds(bool uncapped, bool shed, bool blend, bool unlocked, bool rate_on,
                                              int paced_fps, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = interp_wants_holds(uncapped, shed, blend, unlocked, rate_on, paced_fps);
    
#else
    (void)uncapped;
    (void)shed;
    (void)blend;
    (void)unlocked;
    (void)rate_on;
    (void)paced_fps;
    (void)cxx;
#endif
}

void interp::pacing::odin_compare_keep_window(int64_t step, int64_t frame, bool one_frame, int64_t cxx) {
#if NSMBU_HAS_ODIN
    const int64_t odin = interp_keep_window(step, frame, one_frame);
    
#else
    (void)step;
    (void)frame;
    (void)one_frame;
    (void)cxx;
#endif
}

void interp::pacing::odin_compare_wait_after_drop(bool one_frame, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = interp_wait_after_drop(one_frame);
    
#else
    (void)one_frame;
    (void)cxx;
#endif
}

void interp::pacing::odin_compare_one_frame_budget(int64_t step, int64_t frame, int64_t cxx) {
#if NSMBU_HAS_ODIN
    const int64_t odin = interp_one_frame_budget(step, frame);
    
#else
    (void)step;
    (void)frame;
    (void)cxx;
#endif
}

void interp::pacing::odin_compare_logic_pass_elapsed(int64_t now, int64_t pass_start, int64_t step_start,
                                                      int64_t logic_pass, int64_t cxx) {
#if NSMBU_HAS_ODIN
    const int64_t odin = interp_logic_pass_elapsed(now, pass_start, step_start, logic_pass);
    
#else
    (void)now;
    (void)pass_start;
    (void)step_start;
    (void)logic_pass;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_skip_to(int phase, int n, int64_t elapsed, int64_t pass, int64_t budget, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("skip_to");
    *out = interp_skip_to(phase, n, elapsed, pass, budget);
    return true;
#else
    (void)phase;
    (void)n;
    (void)elapsed;
    (void)pass;
    (void)budget;
    (void)out;
    return false;
#endif
}

void interp::pacing::odin_compare_skip_to(int phase, int n, int64_t elapsed, int64_t pass, int64_t budget, int cxx) {
#if NSMBU_HAS_ODIN
    const int odin = interp_skip_to(phase, n, elapsed, pass, budget);
    
#else
    (void)phase;
    (void)n;
    (void)elapsed;
    (void)pass;
    (void)budget;
    (void)cxx;
#endif
}

bool interp::pacing::odin_take_slot_step_start(int64_t now, int64_t slot, int64_t frame, int64_t step, bool wait,
                                               int64_t window, int64_t* start, int* how) {
#if NSMBU_HAS_ODIN
    odin_only_log("slot_step_start");
    interp_slot_step_start(now, slot, frame, step, wait, window, start, how);
    return true;
#else
    (void)now;
    (void)slot;
    (void)frame;
    (void)step;
    (void)wait;
    (void)window;
    (void)start;
    (void)how;
    return false;
#endif
}

void interp::pacing::odin_compare_slot_step_start(int64_t now, int64_t slot, int64_t frame, int64_t step, bool wait,
                                                  int64_t window, int64_t cxx_start, int cxx_how) {
#if NSMBU_HAS_ODIN
    int64_t odin_start = 0;
    int odin_how = 0;
    interp_slot_step_start(now, slot, frame, step, wait, window, &odin_start, &odin_how);
    
#else
    (void)now;
    (void)slot;
    (void)frame;
    (void)step;
    (void)wait;
    (void)window;
    (void)cxx_start;
    (void)cxx_how;
#endif
}
