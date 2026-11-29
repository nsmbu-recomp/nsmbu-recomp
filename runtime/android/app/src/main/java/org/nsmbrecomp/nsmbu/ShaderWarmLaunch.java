package org.nsmbrecomp.nsmbu;

import android.content.Context;
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import org.json.JSONObject;

/** Identity and marker for the Android shader warm. The marker lives next to the other app settings. */
public final class ShaderWarmLaunch {
    private ShaderWarmLaunch() { }

    public static File marker(Context context) {
        return new File(AndroidUserDirectories.config(context.getExternalFilesDir(null)), "shader-warm.json");
    }

    public static String gamePath(Context context) {
        AndroidGame.Selection selection = AndroidGame.selected(context);
        if (selection != null && selection.game != null) return selection.game.getAbsolutePath();
        File pc = PcGameFolder.root(context);
        if (pc != null && new File(pc, "code/red-pro2.rpx").isFile()) return pc.getAbsolutePath();
        return null;
    }

    public static String identity(Context context) {
        return ShaderWarm.identity(libraryId(context), version(context), driverId(context),
            android.os.Build.FINGERPRINT == null ? "" : android.os.Build.FINGERPRINT);
    }

    /** False when storage is missing, so Play can still open the game. */
    public static boolean needed(Context context) {
        try {
            if (context.getExternalFilesDir(null) == null) return false;
            File marker = marker(context);
            String identity = identity(context);
            if (!marker.isFile()) return true;
            JSONObject value = SetupStore.read(marker);
            if (value.optInt("schema") != 1) return true;
            return ShaderWarm.needed(value.optString("identity", ""), value.optString("status", ""), identity);
        } catch (Exception failure) {
            return context.getExternalFilesDir(null) != null;
        }
    }

    private static long version(Context context) {
        try {
            return context.getPackageManager().getPackageInfo(context.getPackageName(), 0).getLongVersionCode();
        } catch (Exception failure) {
            return 0;
        }
    }

    private static String libraryId(Context context) {
        File active = new File(AndroidGame.storage(context), "active.json");
        if (!active.isFile()) return "bundled";
        try {
            String sha = SetupStore.read(active).optString("sha256", "");
            return sha.isEmpty() ? "bundled" : sha;
        } catch (Exception failure) {
            return "bundled";
        }
    }

    /** The selected custom driver id, or "system". Same 64-byte cap as the native driver store. */
    private static String driverId(Context context) {
        File file = new File(context.getFilesDir(), "gpu-drivers/selected");
        if (!file.isFile() || file.length() == 0 || file.length() > 64) return "system";
        try {
            String id = new String(Files.readAllBytes(file.toPath()), StandardCharsets.UTF_8).trim();
            int line = id.indexOf('\n');
            if (line >= 0) id = id.substring(0, line).trim();
            return id.isEmpty() ? "system" : id;
        } catch (Exception failure) {
            return "system";
        }
    }
}
