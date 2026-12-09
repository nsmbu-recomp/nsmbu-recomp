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

4. On the Odin 3, do the action that showed the failure.
   Read the screen and `adb logcat` for that action.
   Done when the Odin 3 shows the corrected result.
