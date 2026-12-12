package org.nsmbrecomp.nsmbu;

import android.app.ActivityManager;
import android.content.Context;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.util.Log;

/**
 * Low memory. Forwards the Android trim level and, while the game is in front, the free-memory
 * figures. The level map and the trim request live in runtime/src/platform/memory_trim.h.
 * SDL's nativeLowMemory stays unused.
 */
final class MemoryPressure {
    static final long CHECK_INTERVAL_MS = 2000;

    private static native void nativeTrim(int androidLevel);
    private static native void nativeMemory(boolean systemLow, long availBytes, long thresholdBytes, long nowMs);

    private final Context context;
    private final Handler handler = new Handler(Looper.getMainLooper());
    private final ActivityManager.MemoryInfo info = new ActivityManager.MemoryInfo();
    private boolean checking;
    private boolean trimAvailable = true;
    private boolean memoryAvailable = true;

    MemoryPressure(Context context) { this.context = context.getApplicationContext(); }

    private final Runnable check = new Runnable() {
        @Override public void run() {
            if (!checking) return;
            ActivityManager am = (ActivityManager) context.getSystemService(Context.ACTIVITY_SERVICE);
            if (am != null) {
                am.getMemoryInfo(info);
                sendMemory(info.lowMemory, info.availMem, info.threshold, SystemClock.elapsedRealtime());
            }
            handler.postDelayed(this, CHECK_INTERVAL_MS);
        }
    };

    /** onResume: check while the game is in front. */
    void start() {
        if (checking) return;
        checking = true;
        handler.post(check);
    }

    /** onPause. */
    void stop() {
        checking = false;
        handler.removeCallbacks(check);
    }

    /** onTrimMemory. The raw Android level; native code maps it. */
    void onTrimMemory(int trimLevel) {
        if (!trimAvailable) return;
        try {
            nativeTrim(trimLevel);
        } catch (UnsatisfiedLinkError e) {
            trimAvailable = false;
            Log.w("nsmbu", "memory trim not passed: " + e.getMessage());
        }
    }

    private void sendMemory(boolean systemLow, long availBytes, long thresholdBytes, long nowMs) {
        if (!memoryAvailable) return;
        try {
            nativeMemory(systemLow, availBytes, thresholdBytes, nowMs);
        } catch (UnsatisfiedLinkError e) {
            memoryAvailable = false;
            Log.w("nsmbu", "free memory not passed: " + e.getMessage());
        }
    }
}
