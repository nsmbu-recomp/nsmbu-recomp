package org.nsmbrecomp.nsmbu;

import android.content.Intent;
import android.os.Bundle;
import android.util.Log;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.RelativeLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import org.json.JSONObject;
import org.libsdl.app.SDLActivity;

/**
 * Last step of setup, in :shaderwarm. The game compiles shaders hidden under the setup
 * progress screen (the same stage line, bar and detail as install). A throwaway save
 * keeps the player's save unchanged. Back or Skip creates the stop file.
 */
public class ShaderWarmActivity extends SDLActivity {
    private AndroidGame.Selection selection;
    private boolean warming;
    private volatile boolean skipped;
    private volatile boolean handedOff;
    private File stop;
    private File progress;
    private File save;
    private TextView stage;
    private TextView detail;
    private ProgressBar bar;
    private Button skip;
    private final android.os.Handler handler = new android.os.Handler(android.os.Looper.getMainLooper());

    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL3", "main" };
    }

    @Override public void loadLibraries() {
        selection = AndroidGame.selected(this);
        if (selection == null) {
            if (!new File(getApplicationInfo().nativeLibraryDir, "libmain.so").isFile())
                throw new UnsatisfiedLinkError("The game is not set up yet. Open the app from its icon to set it up.");
            super.loadLibraries();
        } else {
            System.loadLibrary("SDL3");
            System.load(selection.library.getAbsolutePath());
            Log.i("nsmbu", "Loaded on-device game " + selection.library.getAbsolutePath());
        }
        if (!warming || stop == null) return;
        nativeSetenv("NSMBU_SHADER_WARM", stop.getAbsolutePath());
        nativeSetenv("NSMBU_HIDDEN_WINDOWS", "1");
        nativeSetenv("NSMBU_NO_AUDIO", "1");
        nativeSetenv("NSMBU_NO_HOST_INPUT", "1");
        nativeSetenv("NSMBU_VK_PRESENT_MODE", "immediate");
        nativeSetenv("NSMBU_LOG_FILE", new File(getCacheDir(), "shader-warm.log").getAbsolutePath());
        String game = ShaderWarmLaunch.gamePath(this);
        if (game != null) nativeSetenv("NSMBU_GAME_DIR", game);
        nativeSetenv("NSMBU_SAVE_DIR", save.getAbsolutePath());
    }

    @Override protected String getMainSharedObject() {
        return selection != null ? selection.library.getAbsolutePath() : super.getMainSharedObject();
    }

    @Override protected String[] getArguments() {
        return new String[0];
    }

    @Override protected void onCreate(Bundle savedInstanceState) {
        File cache = getCacheDir();
        stop = new File(cache, "shader-warm-stop");
        progress = new File(cache, "shader-warm-stop.progress");
        save = new File(cache, "shader-warm-save");
        warming = ShaderWarmLaunch.needed(this);
        if (warming) {
            stop.delete();
            progress.delete();
            deleteTree(save);
            if (!save.isDirectory() && !save.mkdirs()) warming = false;
        }
        if (!warming) startGame();
        super.onCreate(savedInstanceState);
        if (!warming) {
            mBrokenLibraries = true;
            finish();
            return;
        }
        if (mBrokenLibraries) return;
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        try {
            HeatGuardDevice.publish(android.os.Build.MANUFACTURER, android.os.Build.BRAND, android.os.Build.MODEL);
        } catch (UnsatisfiedLinkError ignored) { }
        if (mLayout == null) return;
        mLayout.addView(setupScreen(), new RelativeLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
    }

    /** Same progress screen as setup: the game surface stays covered. */
    private View setupScreen() {
        android.util.DisplayMetrics metrics = getResources().getDisplayMetrics();
        int padding = (int) (24 * metrics.density);
        int gap = (int) (12 * metrics.density);
        LinearLayout layout = new LinearLayout(this);
        layout.setOrientation(LinearLayout.VERTICAL);
        layout.setPadding(padding, padding, padding, padding);
        layout.setBackgroundColor(0xFF101418);
        layout.setClickable(true);
        TextView title = new TextView(this);
        title.setText(R.string.app_name);
        title.setTextSize(28);
        title.setTypeface(android.graphics.Typeface.DEFAULT_BOLD);
        title.setTextColor(0xFFFFFFFF);
        layout.addView(title);
        stage = new TextView(this);
        stage.setText(R.string.shader_warm_counting);
        stage.setTextSize(20);
        stage.setTextColor(0xFFE8EEF2);
        stage.setPadding(0, gap, 0, 0);
        layout.addView(stage);
        bar = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        bar.setIndeterminate(true);
        bar.setMax(1000);
        bar.setProgress(0);
        bar.setMinimumHeight((int) (8 * metrics.density));
        bar.setProgressTintList(android.content.res.ColorStateList.valueOf(0xFF4C9BE8));
        bar.setProgressBackgroundTintList(android.content.res.ColorStateList.valueOf(0xFF2C3840));
        LinearLayout.LayoutParams barPos = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, (int) (8 * metrics.density));
        barPos.topMargin = gap;
        layout.addView(bar, barPos);
        detail = new TextView(this);
        detail.setText(R.string.shader_warm_detail);
        detail.setTextSize(16);
        detail.setTextColor(0xFFC5CED6);
        detail.setPadding(0, gap / 2, 0, gap);
        layout.addView(detail);
        skip = new Button(this);
        skip.setText(R.string.shader_warm_skip);
        skip.setOnClickListener(view -> skip());
        layout.addView(skip);
        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        scroll.setBackgroundColor(0xFF101418);
        scroll.addView(layout, new ViewGroup.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));
        return scroll;
    }

    private final Runnable poll = new Runnable() {
        @Override public void run() {
            long compiled = -1;
            long total = -1;
            try {
                String body = new String(Files.readAllBytes(progress.toPath()), StandardCharsets.UTF_8);
                compiled = ShaderWarm.compiled(body);
                total = ShaderWarm.total(body);
            } catch (Exception ignored) { }
            if (!skipped && total > 0 && compiled >= 0) {
                int shownDone = compiled > Integer.MAX_VALUE ? Integer.MAX_VALUE : (int) compiled;
                int shownTotal = total > Integer.MAX_VALUE ? Integer.MAX_VALUE : (int) total;
                if (shownDone > shownTotal) shownDone = shownTotal;
                if (stage != null) stage.setText(R.string.shader_warm);
                if (detail != null) detail.setText(getString(R.string.shader_warm_count_of, shownDone, shownTotal));
                if (bar != null) {
                    bar.setIndeterminate(false);
                    bar.setMax(Math.max(shownTotal, 1));
                    bar.setProgress(shownDone);
                }
            } else if (!skipped) {
                if (stage != null) stage.setText(R.string.shader_warm_counting);
                if (bar != null) bar.setIndeterminate(true);
            }
            handler.postDelayed(this, 500);
        }
    };

    private boolean blocksWarmInput() {
        return warming && !skipped && !mBrokenLibraries;
    }

    private static boolean isControllerKey(KeyEvent event) {
        int source = event.getSource();
        if ((source & InputDevice.SOURCE_GAMEPAD) != 0 || (source & InputDevice.SOURCE_JOYSTICK) != 0
                || (source & InputDevice.SOURCE_DPAD) != 0)
            return true;
        int code = event.getKeyCode();
        return KeyEvent.isGamepadButton(code) || code == KeyEvent.KEYCODE_DPAD_UP || code == KeyEvent.KEYCODE_DPAD_DOWN
                || code == KeyEvent.KEYCODE_DPAD_LEFT || code == KeyEvent.KEYCODE_DPAD_RIGHT
                || code == KeyEvent.KEYCODE_DPAD_CENTER;
    }

    private void skip() {
        if (skipped || stop == null) return;
        skipped = true;
        try (FileOutputStream out = new FileOutputStream(stop)) {
            out.getFD().sync();
        } catch (IOException ignored) { }
        if (stage != null) stage.setText(R.string.shader_warm_stopping);
        if (skip != null) skip.setEnabled(false);
        handler.postDelayed(() -> { if (!isFinishing()) finish(); }, 8000);
    }

    @Override public boolean dispatchKeyEvent(KeyEvent event) {
        if (!blocksWarmInput()) return super.dispatchKeyEvent(event);
        int keyCode = event.getKeyCode();
        if (keyCode == KeyEvent.KEYCODE_BACK) {
            if (event.getAction() == KeyEvent.ACTION_UP) skip();
            return true;
        }
        if (keyCode == KeyEvent.KEYCODE_BUTTON_START && event.getAction() == KeyEvent.ACTION_UP) {
            skip();
            return true;
        }
        if (isControllerKey(event)) return true;
        return super.dispatchKeyEvent(event);
    }

    @Override public boolean onGenericMotionEvent(MotionEvent event) {
        if (blocksWarmInput()) {
            int source = event.getSource();
            if ((source & InputDevice.SOURCE_JOYSTICK) != 0 || (source & InputDevice.SOURCE_GAMEPAD) != 0)
                return true;
        }
        return super.onGenericMotionEvent(event);
    }

    @Override protected void onResume() {
        super.onResume();
        if (warming && !mBrokenLibraries) handler.post(poll);
    }

    @Override protected void onPause() {
        handler.removeCallbacks(poll);
        super.onPause();
    }

    @Override protected void onNativeMainReturned() {
        // SDL cleanup then restarts this activity and calls System.exit, so onDestroy does not run.
        handOff();
    }

    @Override protected void onDestroy() {
        handler.removeCallbacksAndMessages(null);
        handOff();
        super.onDestroy();
        if (warming && !mBrokenLibraries)
            android.os.Process.killProcess(android.os.Process.myPid());
    }

    /** Save a finished warm and open the game. A destroy before the run ends does not save. */
    private void handOff() {
        synchronized (this) {
            if (handedOff || !warming || mBrokenLibraries) return;
            if (!skipped && !mSDLMainFinished && !warmCompleted()) return;
            if (!record()) return;
            handedOff = true;
        }
        startGame();
    }

    private boolean warmCompleted() {
        if (progress == null) return false;
        try {
            return ShaderWarm.finished(new String(Files.readAllBytes(progress.toPath()), StandardCharsets.UTF_8));
        } catch (Exception ignored) {
            return false;
        }
    }

    private boolean record() {
        long compiled = -1;
        try {
            compiled = ShaderWarm.compiled(new String(Files.readAllBytes(progress.toPath()), StandardCharsets.UTF_8));
        } catch (Exception ignored) { }
        String status = ShaderWarm.statusFor(skipped, compiled);
        try {
            SetupStore.write(ShaderWarmLaunch.marker(this), new JSONObject().put("schema", 1)
                .put("identity", ShaderWarmLaunch.identity(this))
                .put("status", status)
                .put("compiled", Math.max(compiled, 0)));
            Log.i("nsmbu", "shader warm recorded " + status);
            return true;
        } catch (Exception failure) {
            Log.e("nsmbu", "shader warm record failed", failure);
            return false;
        }
    }

    private void startGame() {
        startActivity(new Intent(this, NsmbuActivity.class)
            .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TOP));
    }

    private static void deleteTree(File file) {
        File[] children = file.listFiles();
        if (children != null) for (File child : children) deleteTree(child);
        file.delete();
    }
}
