#include "core/odin_log.h"

#include <cstdint>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" int audio_output_parse(const char* s);
extern "C" bool audio_gamepad_audible(float tv_value, float tv_target, uint32_t tv_frames, float drc_value,
                                      float drc_target, uint32_t drc_frames);
extern "C" void audio_output_update(int source, bool faders_ok, float tv_value, float tv_target, uint32_t tv_frames,
                                    float drc_value, float drc_target, uint32_t drc_frames, int* play_tv,
                                    int* play_drc);
#endif

namespace audio {

bool odin_take_audio_parse(const char* s, int* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("audio_parse");
    *out = audio_output_parse(s);
    return true;
#else
    (void)s;
    (void)out;
    return false;
#endif
}

bool odin_take_gamepad_audible(float tv_value, float tv_target, uint32_t tv_frames, float drc_value, float drc_target,
                               uint32_t drc_frames, bool* out) {
#if NSMBU_HAS_ODIN
    odin_only_log("gamepad_audible");
    *out = audio_gamepad_audible(tv_value, tv_target, tv_frames, drc_value, drc_target, drc_frames);
    return true;
#else
    (void)tv_value;
    (void)tv_target;
    (void)tv_frames;
    (void)drc_value;
    (void)drc_target;
    (void)drc_frames;
    (void)out;
    return false;
#endif
}

bool odin_take_audio_output_update(int source, bool faders_ok, float tv_value, float tv_target, uint32_t tv_frames,
                                   float drc_value, float drc_target, uint32_t drc_frames, bool* play_tv,
                                   bool* play_drc) {
#if NSMBU_HAS_ODIN
    odin_only_log("audio_output_update");
    int tv = 0;
    int drc = 0;
    audio_output_update(source, faders_ok, tv_value, tv_target, tv_frames, drc_value, drc_target, drc_frames, &tv,
                        &drc);
    *play_tv = tv != 0;
    *play_drc = drc != 0;
    return true;
#else
    (void)source;
    (void)faders_ok;
    (void)tv_value;
    (void)tv_target;
    (void)tv_frames;
    (void)drc_value;
    (void)drc_target;
    (void)drc_frames;
    (void)play_tv;
    (void)play_drc;
    return false;
#endif
}

void odin_compare_audio_parse(const char* s, int cxx) {
#if NSMBU_HAS_ODIN
    const int odin = audio_output_parse(s);
    if (cxx != odin)
        log_msg("[odin] DIFFER audio_output_parse s=%s cpp=%d odin=%d", s ? s : "(null)", cxx, odin);
#else
    (void)s;
    (void)cxx;
#endif
}

void odin_compare_gamepad_audible(float tv_value, float tv_target, uint32_t tv_frames, float drc_value,
                                  float drc_target, uint32_t drc_frames, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = audio_gamepad_audible(tv_value, tv_target, tv_frames, drc_value, drc_target, drc_frames);
    if (cxx != odin) {
        log_msg("[odin] DIFFER audio_gamepad_audible tv=%g/%g frames=%u drc=%g/%g frames=%u cpp=%d odin=%d", tv_value,
                tv_target, tv_frames, drc_value, drc_target, drc_frames, (int)cxx, (int)odin);
    }
#else
    (void)tv_value;
    (void)tv_target;
    (void)tv_frames;
    (void)drc_value;
    (void)drc_target;
    (void)drc_frames;
    (void)cxx;
#endif
}

void odin_compare_audio_output_update(int source, bool faders_ok, float tv_value, float tv_target, uint32_t tv_frames,
                                      float drc_value, float drc_target, uint32_t drc_frames, bool cxx_play_tv,
                                      bool cxx_play_drc) {
#if NSMBU_HAS_ODIN
    int odin_play_tv = 0;
    int odin_play_drc = 0;
    audio_output_update(source, faders_ok, tv_value, tv_target, tv_frames, drc_value, drc_target, drc_frames,
                        &odin_play_tv, &odin_play_drc);
    if (cxx_play_tv != (odin_play_tv != 0) || cxx_play_drc != (odin_play_drc != 0)) {
        log_msg("[odin] DIFFER audio_output_update source=%d faders_ok=%d cpp_play_tv=%d cpp_play_drc=%d "
                "odin_play_tv=%d odin_play_drc=%d",
                source, (int)faders_ok, (int)cxx_play_tv, (int)cxx_play_drc, odin_play_tv, odin_play_drc);
    }
#else
    (void)source;
    (void)faders_ok;
    (void)tv_value;
    (void)tv_target;
    (void)tv_frames;
    (void)drc_value;
    (void)drc_target;
    (void)drc_frames;
    (void)cxx_play_tv;
    (void)cxx_play_drc;
#endif
}

} // namespace audio