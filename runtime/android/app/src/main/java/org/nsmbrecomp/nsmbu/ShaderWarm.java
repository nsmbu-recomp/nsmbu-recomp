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

    /** Compiled count from a "done total detail" progress file, or -1 when the file has no count. */
    public static long compiled(String body) {
        if (body == null) return -1;
        String line = body.trim();
        if (line.isEmpty()) return -1;
        int split = line.lastIndexOf('\n');
        if (split >= 0) line = line.substring(split + 1).trim();
        int space = line.indexOf(' ');
        try {
            long done = Long.parseLong(space < 0 ? line : line.substring(0, space));
            return done < 0 ? -1 : done;
        } catch (NumberFormatException ignored) {
            return -1;
        }
    }
}
