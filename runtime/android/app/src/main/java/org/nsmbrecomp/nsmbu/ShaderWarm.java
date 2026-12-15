package org.nsmbrecomp.nsmbu;

/** When Android should run the game once to compile shaders, and how that run is recorded. */
public final class ShaderWarm {
    private ShaderWarm() { }

    /** Library, app version, GPU driver and OS fingerprint. A change compiles again. */
    public static String identity(String library, long version, String driver, String fingerprint) {
        if (library == null || library.isEmpty()) library = "bundled";
        if (driver == null || driver.isEmpty()) driver = "system";
        if (fingerprint == null) fingerprint = "";
        return library + "\n" + version + "\n" + driver + "\n" + fingerprint;
    }

    /** True when this identity has no usable ready, skipped or empty record. */
    public static boolean needed(String recordedIdentity, String status, String identity) {
        if (identity == null || identity.isEmpty()) return false;
        if (!identity.equals(recordedIdentity)) return true;
        return !"ready".equals(status) && !"skipped".equals(status) && !"empty".equals(status);
    }

    /** ready: shaders compiled. skipped: the player left the step. empty: the run compiled none. */
    public static String statusFor(boolean skipped, long compiled) {
        if (skipped) return "skipped";
        if (compiled > 0) return "ready";
        return "empty";
    }

    /**
     * True when the progress line is a finished warm.
     * These details match decide_shader_warm in shader_warm.h.
     * "Counting shaders" and "N of M shaders" are still in progress.
     */
    public static boolean finished(String body) {
        String detail = detail(body);
        return detail.equals("Shaders compiled")
            || detail.equals("Stopped")
            || detail.equals("Stopped after the time limit")
            || detail.equals("Some shaders are still not compiled")
            || detail.equals("No shaders to compile");
    }

    /** Compiled count from a "done total detail" progress file, or -1 when the file has no count. */
    public static long compiled(String body) {
        return field(body, 0);
    }

    /** Shader count from a "done total detail" progress file, or -1 when the file has no total. */
    public static long total(String body) {
        return field(body, 1);
    }

    private static String detail(String body) {
        if (body == null) return "";
        String line = body.trim();
        if (line.isEmpty()) return "";
        int split = line.lastIndexOf('\n');
        if (split >= 0) line = line.substring(split + 1).trim();
        int first = line.indexOf(' ');
        if (first < 0) return "";
        int second = line.indexOf(' ', first + 1);
        if (second < 0) return "";
        return line.substring(second + 1).trim();
    }

    private static long field(String body, int index) {
        if (body == null) return -1;
        String line = body.trim();
        if (line.isEmpty()) return -1;
        int split = line.lastIndexOf('\n');
        if (split >= 0) line = line.substring(split + 1).trim();
        String[] parts = line.split(" ");
        if (index >= parts.length || parts[index].isEmpty()) return -1;
        try {
            long value = Long.parseLong(parts[index]);
            return value < 0 ? -1 : value;
        } catch (NumberFormatException ignored) {
            return -1;
        }
    }
}
