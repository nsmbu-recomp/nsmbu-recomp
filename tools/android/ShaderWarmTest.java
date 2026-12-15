import org.nsmbrecomp.nsmbu.ShaderWarm;

public final class ShaderWarmTest {
    public static void main(String[] args) {
        String id = ShaderWarm.identity("abc", 12, "system", "fp");
        if (!id.equals("abc\n12\nsystem\nfp")) throw new AssertionError(id);
        if (!ShaderWarm.identity("", 1, "", null).equals("bundled\n1\nsystem\n")) throw new AssertionError("defaults");
        if (!ShaderWarm.needed(null, null, id)) throw new AssertionError("missing record");
        if (ShaderWarm.needed(id, "ready", id)) throw new AssertionError("ready");
        if (ShaderWarm.needed(id, "skipped", id)) throw new AssertionError("skipped");
        if (ShaderWarm.needed(id, "empty", id)) throw new AssertionError("empty");
        if (!ShaderWarm.needed(id, "ready", ShaderWarm.identity("other", 12, "system", "fp")))
            throw new AssertionError("other library");
        if (ShaderWarm.needed(id, "ready", "")) throw new AssertionError("blank identity");
        if (ShaderWarm.compiled(null) != -1) throw new AssertionError("null progress");
        if (ShaderWarm.compiled("nope") != -1) throw new AssertionError("bad progress");
        if (ShaderWarm.compiled("4 0 4 shaders compiled\n") != 4) throw new AssertionError("count");
        if (ShaderWarm.compiled("1 0 one\n9 0 nine\n") != 9) throw new AssertionError("last line");
        if (ShaderWarm.compiled("4 40 4 of 40 shaders\n") != 4) throw new AssertionError("done with total");
        if (ShaderWarm.total(null) != -1) throw new AssertionError("null total");
        if (ShaderWarm.total("4") != -1) throw new AssertionError("missing total");
        if (ShaderWarm.total("4 0 count\n") != 0) throw new AssertionError("unknown total");
        if (ShaderWarm.total("1 0 one\n9 40 nine\n") != 40) throw new AssertionError("last total");
        if (!"skipped".equals(ShaderWarm.statusFor(true, 9))) throw new AssertionError("skip status");
        if (!"ready".equals(ShaderWarm.statusFor(false, 9))) throw new AssertionError("ready status");
        if (!"empty".equals(ShaderWarm.statusFor(false, 0))) throw new AssertionError("empty status");
        if (!"empty".equals(ShaderWarm.statusFor(false, -1))) throw new AssertionError("missing count");
        if (!ShaderWarm.finished("15 15 Shaders compiled\n")) throw new AssertionError("compiled");
        if (!ShaderWarm.finished("0 0 No shaders to compile\n")) throw new AssertionError("empty run");
        if (!ShaderWarm.finished("4 10 Some shaders are still not compiled\n")) throw new AssertionError("stall");
        if (!ShaderWarm.finished("4 10 Stopped after the time limit\n")) throw new AssertionError("time limit");
        if (!ShaderWarm.finished("1 0 one\n4 10 Stopped\n")) throw new AssertionError("last finished line");
        if (ShaderWarm.finished(null)) throw new AssertionError("null finished");
        if (ShaderWarm.finished("15 0 Counting shaders\n")) throw new AssertionError("counting");
        if (ShaderWarm.finished("15 15 15 of 15 shaders\n")) throw new AssertionError("in progress");
    }
}
