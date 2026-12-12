#include "platform/memory_trim.h"

#ifdef __ANDROID__
#include <jni.h>

static memory_trim::Spacing g_spacing;

extern "C" JNIEXPORT void JNICALL
Java_org_nsmbrecomp_nsmbu_MemoryPressure_nativeTrim(JNIEnv*, jclass, jint level) {
    memory_trim::note_android_trim(int(level));
}

extern "C" JNIEXPORT void JNICALL
Java_org_nsmbrecomp_nsmbu_MemoryPressure_nativeMemory(JNIEnv*, jclass, jboolean systemLow, jlong avail,
                                                      jlong threshold, jlong nowMs) {
    memory_trim::note_memory(systemLow == JNI_TRUE, static_cast<long long>(avail),
                             static_cast<long long>(threshold), static_cast<long long>(nowMs), g_spacing);
}
#endif
