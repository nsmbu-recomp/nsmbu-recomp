import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
APP = ROOT / "runtime/android/app/src/main"
JAVA = APP / "java/org/nsmbrecomp/nsmbu"


def text(path):
    return (ROOT / path).read_text()


class PhoneWiring(unittest.TestCase):
    def test_heat_guard_jni_matches_the_java_class(self):
        native = text("runtime/src/platform/perf_hint.cpp")
        self.assertIn("Java_org_nsmbrecomp_nsmbu_HeatGuardDevice_nativeSetDeviceClass", native)
        self.assertIn("private static native void nativeSetDeviceClass(int deviceClass);", text(JAVA / "HeatGuardDevice.java"))
        self.assertIn('M(HEAT_GUARD, "NSMBU_HEAT_GUARD", Value, Session, "", placed)', text("runtime/src/core/env.h"))

    def test_shared_logs_are_the_ones_the_runtime_writes(self):
        main = text("runtime/src/main.cpp")
        for name in ("nsmbu.log", "nsmbu-previous.log"):
            self.assertIn(name, main)
            self.assertIn('"%s"' % name, text(JAVA / "LogShare.java"))
        self.assertIn('new File(AndroidUserDirectories.config(root), "logs")', text(JAVA / "LogShare.java"))
        self.assertIn("SetupLogFiles.sources", text(JAVA / "LogShare.java"))
        for name in ("host.json", "state.json", "translation.log", "compile.log", "extract.log", "link.log"):
            self.assertIn('"%s"' % name, text(JAVA / "SetupLogFiles.java"))
        self.assertIn('return config_dir() + "/logs";', text("runtime/src/platform/host.h"))
        self.assertNotRegex(main, r"#ifdef __ANDROID__\s*\n\s*if \(!e \|\| !\*e\) return;")

    def test_touch_controls_jni_matches_the_java_natives(self):
        native = text("runtime/src/platform/touch_pad.cpp")
        natives = re.findall(r"private static native \w+ (\w+)\(", text(JAVA / "TouchControls.java"))
        self.assertEqual(sorted(natives), sorted(re.findall(r"Java_org_nsmbrecomp_nsmbu_TouchControls_(\w+)\(", native)))
        self.assertIn("runtime/src/platform/touch_pad.cpp", text("CMakeLists.txt"))
        self.assertIn("new TouchControls(this)", text(JAVA / "NsmbuActivity.java"))

    def test_phone_rumble_reaches_the_activity(self):
        self.assertIn('GetStaticMethodID(cls,"phoneRumble","(I)V")', text("runtime/src/platform/input_sdl.cpp"))
        self.assertIn("public static void phoneRumble(int level)", text(JAVA / "NsmbuActivity.java"))
        self.assertIn('M(PHONE_RUMBLE, "NSMBU_PHONE_RUMBLE", Value, Input, "", placed)', text("runtime/src/core/env.h"))

    def test_installer_opens_again_after_a_new_install(self):
        setup = text(JAVA / "SetupActivity.java")
        self.assertIn("seen_version", setup)
        self.assertNotIn("played_update_time", setup)
        self.assertIn("needsRebuild", setup)
        self.assertIn("setup_rebuild", setup)
        self.assertIn("show(rebuild, showPlay)", setup)
        self.assertIn("setup_rebuild", text(APP / "res/values/strings.xml"))
        self.assertIn("show_setup", setup)
        self.assertIn("void openInstaller()", text(JAVA / "NsmbuActivity.java"))
        setup_activity = re.search(r'<activity android:name="\.SetupActivity".*?>', text(APP / "AndroidManifest.xml"), re.S)
        self.assertIsNotNone(setup_activity)
        self.assertIn('android:process=":setup"', setup_activity.group(0))
        self.assertNotIn("SkipInstaller", setup)
        self.assertNotIn("setup_skip_installer", text(APP / "res/values/strings.xml"))
        overlay = text("runtime/src/overlay/overlay.cpp")
        self.assertIn("Quit to the installer", overlay)
        self.assertIn("openInstaller", overlay)
        self.assertIn("kAndroid", overlay)
        self.assertIn('"Debug", "Android"', overlay)
        self.assertNotIn("skipInstaller", overlay)
        shortcuts = text(APP / "res/xml/shortcuts.xml")
        self.assertIn("game_setup", shortcuts)
        self.assertIn("org.nsmbrecomp.nsmbu.SHOW_SETUP", shortcuts)

    def test_shader_warm_runs_before_the_first_game(self):
        setup = text(JAVA / "SetupActivity.java")
        self.assertIn("ShaderWarmLaunch.needed(this)", setup)
        self.assertIn("ShaderWarmActivity.class", setup)
        manifest = text(APP / "AndroidManifest.xml")
        warm = re.search(r'<activity android:name="\.ShaderWarmActivity".*?/>', manifest, re.S)
        self.assertIsNotNone(warm)
        self.assertIn('android:process=":shaderwarm"', warm.group(0))
        activity = text(JAVA / "ShaderWarmActivity.java")
        for name in ("NSMBU_SHADER_WARM", "NSMBU_NO_AUDIO", "NSMBU_NO_HOST_INPUT",
                     "NSMBU_VK_PRESENT_MODE", "NSMBU_LOG_FILE"):
            self.assertIn('"%s"' % name, activity)
        self.assertIn("NSMBU_SAVE_DIR", activity)
        self.assertIn("shader-warm.json", text(JAVA / "ShaderWarmLaunch.java"))
        self.assertIn("config/nsmbu", text(JAVA / "AndroidUserDirectories.java"))
        strings = text(APP / "res/values/strings.xml")
        for name in ("shader_warm", "shader_warm_counting", "shader_warm_count", "shader_warm_count_of", "shader_warm_detail", "shader_warm_skip"):
            self.assertIn('name="%s"' % name, strings)
        self.assertIn("NSMBU_HIDDEN_WINDOWS", activity)
        self.assertIn("ShaderWarmLaunch.needed", setup)
        self.assertIn("maybeStartShaderWarm", setup)
        self.assertIn("launchShaderWarm", setup)
        self.assertIn("startActivityForResult", setup)
        self.assertIn("SHADER_WARM", setup)
        self.assertIn("ShaderWarm.finished", activity)
        self.assertIn("warmCompleted", activity)
        self.assertIn("onNativeMainReturned", activity)
        warm_logic = text("runtime/src/gfx/shader_warm.h")
        warm_java = text(JAVA / "ShaderWarm.java")
        for detail in ("Shaders compiled", "Stopped after the time limit",
                       "Some shaders are still not compiled", "No shaders to compile"):
            self.assertIn('"%s"' % detail, warm_logic)
            self.assertIn('"%s"' % detail, warm_java)
        sdl_main = text("runtime/android/app/src/main/java/org/libsdl/app/SDLActivity.java").split("class SDLMain", 1)[1]
        self.assertLess(sdl_main.find("onNativeMainReturned()"), sdl_main.find("nativeCleanupMainThread()"))
        self.assertLess(sdl_main.find("mSDLMainFinished = true"), sdl_main.find("nativeCleanupMainThread()"))
        renderer = text("runtime/src/gfx/renderer.cpp")
        self.assertIn('.progress', renderer)
        backend = text("runtime/src/gfx/vulkan/backend.cpp")
        self.assertIn("checkpoint_vulkan_caches", backend)
        self.assertNotIn("quit_game();\n    }\n    SDL_Delay(1);", backend)

    def test_back_opens_settings(self):
        self.assertIn("SDL_SCANCODE_AC_BACK", text("runtime/src/platform/input_sdl.cpp"))
        self.assertIn("SDL_HINT_ANDROID_TRAP_BACK_BUTTON", text("runtime/src/gfx/vulkan/backend.cpp"))

    def test_files_provider_is_system_only_and_protects_the_game(self):
        manifest = text(APP / "AndroidManifest.xml")
        provider = re.search(r'<provider android:name="\.GameFilesProvider".*?</provider>', manifest, re.S)
        self.assertIsNotNone(provider)
        self.assertIn('android:permission="android.permission.MANAGE_DOCUMENTS"', provider.group(0))
        self.assertIn('{"game", "config/nsmbu/shadercache"}', text(JAVA / "GameFilesProvider.java"))
        self.assertIn('@xml/game_mode_config', manifest)
        config = text(APP / "res/xml/game_mode_config.xml")
        self.assertIn('android:allowGameDownscaling="false"', config)
        self.assertIn('android:allowGameFpsOverride="false"', config)


if __name__ == "__main__":
    unittest.main()
