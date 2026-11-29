package org.nsmbrecomp.nsmbu;

import android.content.Intent;
import android.os.Bundle;
import android.util.Log;
import android.view.KeyEvent;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.RelativeLayout;
import android.widget.TextView;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import org.json.JSONObject;
import org.libsdl.app.SDLActivity;

/**
 * Runs the game once in :shaderwarm so Vulkan compiles shaders, then starts the real game.
 * A throwaway save keeps the player's save unchanged. Back or Skip creates the stop file.
 */
public class ShaderWarmActivity extends SDLActivity {
    private AndroidGame.Selection selection;
    private boolean warming;
    private boolean skipped;
    private File stop;
    private File progress;
    private File save;
    private TextView note;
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
        nativeSetenv("NSMBU_NO_AUDIO", "1");
        nativeSetenv("NSMBU_NO_HOST_INPUT", "1");
        nativeSetenv("NSMBU_VK_PRESENT_MODE", "immediate");
        nativeSetenv("NSMBU_LOG_FILE", new File(getCacheDir(), "shader-warm.log").getAbsolutePath());
    }

    @Override protected String getMainSharedObject() {
        return selection != null ? selection.library.getAbsolutePath() : super.getMainSharedObject();
    }

    @Override protected String[] getArguments() {
        String game = ShaderWarmLaunch.gamePath(this);
        String savePath = save.getAbsolutePath();
        if (game == null) return new String[] { "--save", savePath };
        return new String[] { "--game", game, "--save", savePath };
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
        note = new TextView(this);
        note.setText(caption(-1));
        note.setTextColor(android.graphics.Color.WHITE);
        note.setBackgroundColor(0xCC000000);
        note.setTextSize(16);
        note.setPadding(24, 24, 24, 24);
        mLayout.addView(note, new RelativeLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));
        Button skip = new Button(this);
        skip.setText(R.string.shader_warm_skip);
        skip.setOnClickListener(view -> skip());
        RelativeLayout.LayoutParams bottom = new RelativeLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        bottom.addRule(RelativeLayout.ALIGN_PARENT_BOTTOM);
        bottom.addRule(RelativeLayout.CENTER_HORIZONTAL);
        mLayout.addView(skip, bottom);
    }

    private final Runnable poll = new Runnable() {
        @Override public void run() {
            long compiled = -1;
            try {
                compiled = ShaderWarm.compiled(new String(Files.readAllBytes(progress.toPath()), StandardCharsets.UTF_8));
            } catch (Exception ignored) { }
            if (note != null && !skipped) note.setText(caption(compiled));
            handler.postDelayed(this, 500);
        }
    };

    private String caption(long compiled) {
        String head = compiled > 0 ? getString(R.string.shader_warm_count, compiled) : getString(R.string.shader_warm);
        return head + "\n" + getString(R.string.shader_warm_hint);
    }

    private void skip() {
        if (skipped || stop == null) return;
        skipped = true;
        try (FileOutputStream out = new FileOutputStream(stop)) {
            out.getFD().sync();
        } catch (IOException ignored) { }
        if (note != null) note.setText(getString(R.string.shader_warm_stopping));
        handler.postDelayed(() -> { if (!isFinishing()) finish(); }, 8000);
    }

    @Override public boolean dispatchKeyEvent(KeyEvent event) {
        if (event.getKeyCode() == KeyEvent.KEYCODE_BACK) {
            if (event.getAction() == KeyEvent.ACTION_UP) skip();
            return true;
        }
        return super.dispatchKeyEvent(event);
    }

    @Override protected void onResume() {
        super.onResume();
        if (warming && !mBrokenLibraries) handler.post(poll);
    }

    @Override protected void onPause() {
        handler.removeCallbacks(poll);
        super.onPause();
    }

    @Override protected void onDestroy() {
        handler.removeCallbacksAndMessages(null);
        if (warming && !mBrokenLibraries) {
            // A system destroy before the run ends must not count as a finished warm.
            if (skipped || mSDLMainFinished) record();
            startGame();
        }
        super.onDestroy();
        android.os.Process.killProcess(android.os.Process.myPid());
    }

    private void record() {
        long compiled = -1;
        try {
            compiled = ShaderWarm.compiled(new String(Files.readAllBytes(progress.toPath()), StandardCharsets.UTF_8));
        } catch (Exception ignored) { }
        try {
            SetupStore.write(ShaderWarmLaunch.marker(this), new JSONObject().put("schema", 1)
                .put("identity", ShaderWarmLaunch.identity(this))
                .put("status", ShaderWarm.statusFor(skipped, compiled))
                .put("compiled", Math.max(compiled, 0)));
        } catch (Exception ignored) { }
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
