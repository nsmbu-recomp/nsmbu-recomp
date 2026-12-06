
#pragma once
#include "core/env.h"

#include <cstdint>
#include <cstring>

namespace audio {

struct Fader {
    float value = 0, target = 0;
    uint32_t frames = 0;
    float goal() const { return frames ? target : value; }
};

inline bool gamepad_audible_cxx(const Fader& tv, const Fader& drc) {
    if (drc.value <= 0 && drc.goal() <= 0) return false;
    return !(tv.value >= 1 && tv.goal() >= 1);
}

bool odin_take_audio_parse(const char* s, int* out);
bool odin_take_gamepad_audible(float tv_value, float tv_target, uint32_t tv_frames, float drc_value, float drc_target,
                               uint32_t drc_frames, bool* out);
bool odin_take_audio_output_update(int source, bool faders_ok, float tv_value, float tv_target, uint32_t tv_frames,
                                   float drc_value, float drc_target, uint32_t drc_frames, bool* play_tv,
                                   bool* play_drc);
void odin_compare_audio_parse(const char* s, int cxx);
void odin_compare_gamepad_audible(float tv_value, float tv_target, uint32_t tv_frames, float drc_value,
                                  float drc_target, uint32_t drc_frames, bool cxx);
void odin_compare_audio_output_update(int source, bool faders_ok, float tv_value, float tv_target,
                                      uint32_t tv_frames, float drc_value, float drc_target, uint32_t drc_frames,
                                      bool cxx_play_tv, bool cxx_play_drc);

inline bool gamepad_audible(const Fader& tv, const Fader& drc) {
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        bool odin = false;
        if (odin_take_gamepad_audible(tv.value, tv.target, tv.frames, drc.value, drc.target, drc.frames, &odin))
            return odin;
    }
    env::odin_only_note_fallback();
    const bool cxx = gamepad_audible_cxx(tv, drc);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_gamepad_audible(tv.value, tv.target, tv.frames, drc.value, drc.target, drc.frames, cxx);
    return cxx;
}

class OutputSelect {
public:
    enum Source { kAuto, kTv, kGamePad };
    Source source = kAuto;

    static Source parse_cxx(const char* s) {
        if (!s) return kAuto;
        if (!strcmp(s, "tv")) return kTv;
        if (!strcmp(s, "gamepad")) return kGamePad;
        return kAuto;
    }

    static Source parse(const char* s) {
        NSMBU_IF_ODIN(env::odin_bodies_on()) {
            int odin = 0;
            if (odin_take_audio_parse(s, &odin))
                return static_cast<Source>(odin);
        }
        env::odin_only_note_fallback();
        const Source cxx = parse_cxx(s);
        NSMBU_IF_ODIN(env::odin_compare_on())
            odin_compare_audio_parse(s, static_cast<int>(cxx));
        return cxx;
    }

    void update(bool faders_ok, const Fader& tv, const Fader& drc) {
        NSMBU_IF_ODIN(env::odin_bodies_on()) {
            bool tv_on = false;
            bool drc_on = false;
            if (odin_take_audio_output_update(static_cast<int>(source), faders_ok, tv.value, tv.target, tv.frames,
                                              drc.value, drc.target, drc.frames, &tv_on, &drc_on)) {
                play_tv = tv_on;
                play_drc = drc_on;
                return;
            }
        }
        env::odin_only_note_fallback();
        play_tv = source != kGamePad;
        play_drc = source == kGamePad || (source == kAuto && faders_ok && gamepad_audible_cxx(tv, drc));
        NSMBU_IF_ODIN(env::odin_compare_on())
            odin_compare_audio_output_update(static_cast<int>(source), faders_ok, tv.value, tv.target, tv.frames,
                                               drc.value, drc.target, drc.frames, play_tv, play_drc);
    }
    bool play_tv = true, play_drc = false;

    void mix(const int32_t* tv_l, const int32_t* tv_r, const int32_t* drc_l, const int32_t* drc_r, int n, int32_t* out_l,
             int32_t* out_r) const {
        for (int i = 0; i < n; i++) {
            out_l[i] = (play_tv ? tv_l[i] : 0) + (play_drc ? drc_l[i] : 0);
            out_r[i] = (play_tv ? tv_r[i] : 0) + (play_drc ? drc_r[i] : 0);
        }
    }
};

} // namespace audio