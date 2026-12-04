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

void odin_compare_audio_parse(const char* s, int cxx) {
#if NSMBU_HAS_ODIN
    const int odin = audio_output_parse(s);
    log_msg("[odin] audio_output_parse s=%s cpp=%d odin=%d %s", s ? s : "(null)", cxx, odin,
            cxx == odin ? "match" : "differ");
#else
    log_msg("[odin] audio_output_parse s=%s cpp=%d odin=absent", s ? s : "(null)", cxx);
#endif
}

void odin_compare_gamepad_audible(float tv_value, float tv_target, uint32_t tv_frames, float drc_value,
                                  float drc_target, uint32_t drc_frames, bool cxx) {
#if NSMBU_HAS_ODIN
    const bool odin = audio_gamepad_audible(tv_value, tv_target, tv_frames, drc_value, drc_target, drc_frames);
    log_msg("[odin] audio_gamepad_audible tv=%g/%g frames=%u drc=%g/%g frames=%u cpp=%d odin=%d %s", tv_value,
            tv_target, tv_frames, drc_value, drc_target, drc_frames, (int)cxx, (int)odin,
            cxx == odin ? "match" : "differ");
#else
    log_msg("[odin] audio_gamepad_audible tv=%g/%g frames=%u drc=%g/%g frames=%u cpp=%d odin=absent", tv_value,
            tv_target, tv_frames, drc_value, drc_target, drc_frames, (int)cxx);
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
    const bool match = cxx_play_tv == (odin_play_tv != 0) && cxx_play_drc == (odin_play_drc != 0);
    log_msg("[odin] audio_output_update source=%d faders_ok=%d cpp_play_tv=%d cpp_play_drc=%d odin_play_tv=%d "
            "odin_play_drc=%d %s",
            source, (int)faders_ok, (int)cxx_play_tv, (int)cxx_play_drc, odin_play_tv, odin_play_drc,
            match ? "match" : "differ");
#else
    log_msg("[odin] audio_output_update source=%d faders_ok=%d cpp_play_tv=%d cpp_play_drc=%d odin=absent", source,
            (int)faders_ok, (int)cxx_play_tv, (int)cxx_play_drc);
#endif
}

} // namespace audio