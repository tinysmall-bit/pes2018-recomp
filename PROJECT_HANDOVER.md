# PES 2018 Android recompilation — project handover

Branch: `fixv8.2` · Remote: `https://github.com/tinysmall-bit/pes2018-recomp`
Last commit before this document: `dabe96c`

This file records what is built, what is verified, what is not, and the exact next
task. It is deliberately blunt about verification: only claims backed by a command
that ran in this workspace are listed as done.

---

## 1. What the project is

A native Android port of PES 2018. The guest executable is `pes/default.xex`; it is
statically recompiled to C++ and linked into `libpes17.so`, which the Android app
loads. Rendering is Vulkan; the guest's D3D9 calls are translated in
`runtime/gpu/vulkan/`.

| Input | Role | Identity |
| --- | --- | --- |
| `pes/default.xex` | guest executable (only valid build input) | 31,674,368 B, sha256 `18d1e93ee219bd590b2558b6004b05785a36e3bcb01219ef0bcc4bab3552c5d` |
| v0.3.3-rc1 release APK | authoritative PES 2018 engine reference | 42,632,042 B, sha256 `433a6110…5ed9`; its `libpes17.so` sha256 `cd177029…599b` |
| `PES2017-tfix11-halfstep.apk` | Android UI / install / touch-control reference only | 58,744,771 B, sha256 `5933d3a1…2ef2` (`com.pes2017.recomp`, v63, V0.2.5-native) |

The PES 2017 APK is **not** an engine input. It never replaces `default.xex` and is
never a source of guest code.

---

## 2. State of the branch

Clean tree, all work pushed. Commits that matter, newest last:

- `8c1234d` — fallback versionCode 27 / versionName `0.3.3-rc1`.
- `37e25a1` — ARMv8.0 baseline build (`-march=armv8-a -moutline-atomics`), NDK
  `__aarch64_cas8_acq_rel` guard verified in the probe disassembly; the blanket
  "CPU lacks LSE" refusal in `NativeBridge.kt` removed.
- `fc7cd67` — gamepad SELECT opens/closes the pause menu, latched so a held button
  does not repeat; opening pauses the guest, dismissing resumes it.
- `eaee320` — Stretch to Screen, directly below Widescreen; patches the guest camera
  aspect and fills the swapchain.
- `ddcd469` — About shows "Recompiled for Android" / "By Typhon Lhoucine"; the
  repository link was removed from the About page.
- `4646702` — update check disabled (entry hidden, auto check removed).
- `dabe96c` — update check restored and pointed at this repository's releases
  (supersedes `4646702`; the entry is visible and the auto check runs).

Engine build already produced once from the verified XEX: 1434 switch tables, pass 1
converged, 617 generated files (434 MB), `PROFILE=balanced`, 156,440 mapping entries,
283 kernel imports, `libpes17.so` unstripped 375,164,952 B (sha256 `ae13f607…8f0`),
`tools/verify_android_libs.sh` exit 0.

Packaged APK from that build: `PES2018-recomp-v8-credit-ddcd469-debug.apk`,
50,549,043 B, sha256 `d252988a…8e79`; the packaged library (AGP-stripped) sha256
`2180e967…9383` matches the build output after stripping. Uploaded to GoFile as
`https://gofile.io/d/y588KaXz`; the server-side md5/size receipt matched. That APK
predates `dabe96c` and is therefore **not** the current build.

---

## 3. Update checker

`UpdateFeed.kt` parses the GitHub releases JSON (no HTML scraping), picks one asset
per release, and `MainActivity` compares build codes, verifies the APK's SHA-256 and
hands the file to the system installer.

- Feed: `https://api.github.com/repos/tinysmall-bit/pes2018-recomp/releases?per_page=10`
- Download guard: only `.../tinysmall-bit/pes2018-recomp/releases/download/...` is
  accepted, so a foreign APK link cannot be installed.
- Asset choice: `PES2018-recomp-<tag>.apk` first, then any `package-archive` asset,
  then the first `.apk`. Source archives are never considered.
- Prereleases: `allowPrerelease()` is true when the installed build is itself
  `-rc`/`-pad`/`-pr`.
- Install is currently versionCode 27 / `0.3.3-rc1`, so the checker reports the
  installed build as newest unless a release with a higher code appears.

Not verified: the dialog on a real device and a real download + installer hand-off.

---

## 4. Not implemented yet — the actual remaining work

In the order that keeps the tree compiling at every step:

1. **BC texture fallback (Auto / Off / On).** Native side: gate
   `vk::pipeline::BcFormatSampled` (`runtime/gpu/vulkan/pipeline.cpp`, around line
   1103) and `DecodeBc` (`runtime/gpu/vulkan/texture_cache.cpp`, around line 175) on
   a new `PES17_BC_FALLBACK` value; Auto must query
   `vkGetPhysicalDeviceFormatProperties` for BC1–BC5 rather than assume. Android side:
   persistent key in `Prefs.kt`, a row in `activity_settings.xml` +
   `SettingsActivity.kt`, forwarded through the existing JNI options.
2. **Genuine fractional resolutions 0.75x / 1.25x / 1.75x.** `renderer.cpp` (around
   lines 208–220) clamps `PES17_SCALE` to an integer 1..3 and `g.scale` is an int.
   Convert the scale and every consumer (target allocation, rounding/alignment,
   image creation, resolves, presentation) to float, keeping 2x/3x behaviour.
3. **Black textures at 0.5x and 1.5x.** Reproduce with the scale changes; the
   suspicion is a mismatch between the scale used for the render target and the one
   used for the guest's viewport/scissor, not a texture-format issue. Fix the cause;
   do not clamp the scale.
4. **Indonesian (`values-in`) and Arabic (`values-ar`, RTL).** Translate every
   `update_*`, install, settings, dialog and error string; check `supportsRtl` and any
   hard-coded programmatic layouts in `MainActivity.kt` / `SettingsActivity.kt`.
5. **PES 2017 Android feature port**, adapted to PES 2018 paths: first-launch install,
   ISO and extracted-folder sources, SAF file browser, validation, touch controls,
   Edit Controls with saved/restored layouts, Left Stick customization
   (deadzone, sensitivity, curve, angle smoothing, sprint ring), Xbox mappings.
6. **Menus and theme:** PES 2017-inspired main and pause menus, Crystal Blue across
   the app, persistent dark mode.
7. **Final rebuild and delivery:** rebuild `libpes17.so` from `pes/default.xex`,
   `bash gradlew :app:assembleDebug -PprebuiltNative=/tmp/prebuilt`, verify the
   packaged library hash equals the built one, run the tests, upload that exact APK
   to GoFile and confirm size + hash.

---

## 5. Verification status, stated honestly

Verified in this workspace: Kotlin compiles (`:app:compileDebugKotlin` BUILD
SUCCESSFUL after each commit listed above), the native library builds and passes
`tools/verify_android_libs.sh`, the APK's packaged library hash matched the build
output, the GitHub feed parses to the expected tag/asset, host tests run with 8/9
passing (pre-existing `log` failure: "the line keeps its level marker").

Never verified, because this workspace has no Android device, emulator or adb:
loading the ARMv8.0 library on an older Mali phone, the ISO/extracted-folder install
and the game actually starting, SELECT pause in a match, Stretch to Screen on a
tablet, BC fallback rendering, the new scales, and Arabic/Indonesian layout. Any
statement that these work on hardware must come from a real device test.

---

## 6. Environment and build recipes

4 CPUs, 8 GB RAM, 20 GB workspace. JDK `/tmp/tools/jdk`, SDK `/tmp/tools/sdk`
(platform-35, build-tools 35.0.0), NDK `/tmp/tools/android-ndk-r28c`, cmake and ninja
from pip. These live outside the repository and must be reinstalled after an archive
restore.

Native: rerun the generator against `pes/default.xex`, then

```
cmake -S . -B build-android -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=$NDK/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 \
  -DANDROID_STL=c++_shared -DPES17_DIAGNOSTICS=OFF -DPES17_USE_SDL=OFF \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG"
```

`PES_ARMV82=ON` keeps the old LSE-only path; the default is the ARMv8.0 baseline.

Android: `echo "sdk.dir=/tmp/tools/sdk" > android/local.properties`, then
`bash gradlew --no-daemon :app:assembleDebug -PprebuiltNative=/tmp/prebuilt`
(`gradlew` is not executable; invoke it through `bash`). Remove `local.properties`
afterwards. Host tests need the NDK's `vulkan` and `vk_video` headers copied to a
directory and passed as `-DCMAKE_CXX_FLAGS="-I<that dir>"`, because the Android
sysroot include breaks the host build.

## 7. Known gaps found while writing this

The GitHub URL is still present as text in `res/layout-port/activity_main.xml` and
`res/layout/activity_about.xml`; the link is now corrected to
`tinysmall-bit/pes2018-recomp`, but the original requirement was that the About page
carry no repository link at all, so those two nodes still have to be removed.

`res/layout-port/activity_main.xml` is a separate launcher layout from
`res/layout/activity_main.xml`: any menu change has to be made in both, which is easy
to miss.
