---
name: verify-android
description: "Check an Android fix on the connected Odin 3. Use when a change is for the Android app, an APK, or a bug that shows on Android."
---

# Verify Android

The result is what the Odin 3 shows after it runs the build that contains the change.
A host test, a source edit, or an APK that is not on the device is not that result.

1. Name the failure the Odin 3 can show.
   Done when you can point at the bad screen, log line, or crash.

2. Confirm the connected device is the Odin 3.
   `adb devices -l` lists it as model `Odin3`.
   Done when that device is in the `device` state.
   If it is not connected, stop. The fix is unverified.

3. Install the build that contains the change.
   `just android` builds the APK, installs it, and launches the setup screen.
   When more than one device is attached, pass `--device` with the Odin 3 serial.
   `just android --install-only` installs an existing APK and launches it.
   Done when `adb install` succeeds and `org.nsmbrecomp.nsmbu` shows an update time after the change.

   An APK install updates the launcher and Java code, it does not replace the compiled game under the app `files` tree until **Rebuild the game** finishes in setup.
   For a Play or icon crash, logcat and whether Play opens native code are enough to verify a Java-only fix.
   In-game **Settings -> Version** can stay on an older library until rebuild, use `adb shell dumpsys package org.nsmbrecomp.nsmbu` `versionName` / `versionCode` for the APK you installed.

4. On the Odin 3, do the action that showed the failure.
   Read the screen and `adb logcat` for that action.
   Done when the Odin 3 shows the corrected result.
