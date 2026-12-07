# PES 2018 Android recompilation — project handover

**This file is the source of truth for a fresh coding agent.** It separates what was
verified with a command in the workspace (VERIFIED), what the previous session
reported (REPORTED), what is inferred (INFERRED) and what is unknown (UNKNOWN).

Repository: `https://github.com/tinysmall-bit/pes2018-recomp` · branch `fixv8.2` ·
HEAD at the start of this session `ef2154f0664a5c6aa46c294ae46c0b3d086ff11e`
(“Build checkpoint: document the warm tree and where its parts live”), which equals
`origin/fixv8.2` with a clean tree.

---

## 1. What the project is

A native Android port of *PES 2018* (Xbox 360). The guest executable `default.xex`
is statically recompiled to C++ (XenonRecomp) and linked into `libpes17.so`; a host
runtime replaces the console kernel, GPU (Vulkan) and audio; a Kotlin app installs
the game files, configures the run and starts the native library.

Three different artifacts, never interchangeable:

| Artifact | Role | Identity |
| --- | --- | --- |
| `default.xex` | the only valid guest input | 31,674,368 B, sha256 `18d1e93ee219bd590b2558b6004b05785a36e3bcb01219ef0bccb4bab3552c5d` |
| the engine APK | authoritative native-engine reference (binary only, no source) | see §5 |
| `PES2017-tfix11-halfstep.apk` | Android-side feature reference only (`com.pes2017.recomp`) | see §6 |

---

## 2. Source-tree map (read these first)

| Path | What lives there |
| --- | --- |
| `runtime/gpu/vulkan/` | the Vulkan renderer: `renderer.cpp` (init, scale, MSAA), `renderer_state.h` (`State`, `HostCoord`/`HostOf`/`Scaled`, `g.scale`), `renderer_targets.cpp` (`MakeImage`), `renderer_draw.cpp` (viewport/scissor/depth bias), `renderer_resolve.cpp` (resolves, kit write-back), `pipeline.cpp` (device features, per-format BC probe, `BcFormatSampled`), `texture_cache.cpp` (`DecodeInSoftware`, `DecodeBc`, staging), `bc_decoder.cpp/.h` (BC1–BC5 software decode, ASTC transcode, fallback modes), `shader_translator.cpp` (Xenos ucode → SPIR-V) |
| `runtime/kernel/`, `runtime/apu/`, `runtime/gpu/` | guest kernel, XMA audio, GPU command processor |
| `runtime/android/` | JNI (`jni.cpp`), paths, perf; `runtime/` switch handling in `env.h`/`settings.cpp` |
| `android/app/src/main/java/com/pes2017/recomp/` | the Android app (namespace stays `com.pes2017.recomp`, applicationId `com.pes2018.recomp`): `MainActivity`, `GameActivity` (surface, input, `applyOptions()` → `PES17_*` switches), `SettingsActivity`, `QuickGraphics`, `ControlsEditorActivity`, `ControlLayout`, `TouchOverlayView`, `InstallActivity`, `GameFolderActivity`, `FileBrowserActivity`, `UpdateFeed`, `Prefs` |
| `android/app/src/main/res/` | layouts (`activity_settings.xml`, plus a separate `layout-port/activity_main.xml` — menu changes must be made in both), `values/strings*.xml`, `values/themes.xml`, `values/colors.xml` |
| `CMakeLists.txt`, `cmake/`, `build.sh`, `tools/` | native build (Android + host), generator, verification (`tools/verify_android_libs.sh`) |
| `tests/` | host checks (see §10) |
| `docs/` | `switches.md` (`PES17_*`), `rendering.md`, `textures.md`, `shaders.md`, `PES2018.md`, `patches.md` |

Key runtime switches: `PES17_SCALE`, `PES17_SCENE_SCALE`, `PES17_BC_ASTC`,
`PES17_FORCE_BC_HW`, `PES17_ADRENO_BC`, and the new `PES17_BC_FALLBACK`.

---

## 3. Checkpoint recovery (done this session)

Four GoFile parts, **retrieved and verified**:

| Part | Bytes | MD5 (matches the previous session's table) | Download id |
| --- | --- | --- | --- |
| part-00 | 419,430,400 | `856245cf29f1ea1a9eb6efe429ca2753` | `k1N3AWov` |
| part-01 | 419,430,400 | `b45f207a3a66b621d3b4e45328fc01cf` | `x0uhMH9D` |
| part-02 | 419,430,400 | `09fbefad31eaeb7b59fc9800686cddc6` | `bo6rok4m` |
| part-03 | 285,068,020 | `b617cd96b782ece1ed4bf330128498eb` | `y5EPQZpN` |

Concatenated size 1,543,359,220 B (matches `BUILD_CHECKPOINT.md`). Sha256 of the
parts: 24e7c536… (00), 31340eff… (01), 55e51af6… (02), 10f8797c… (03). The archive is
one **zstd** frame (`28 b5 2f fd`), i.e. `tar.zst`; `BUILD_CHECKPOINT.md`'s
"24e7c536…" is part-00's hash, not the archive's.

**GoFile access, for the next agent:** `api.gofile.io` content listing now answers
`error-notPremium` for guest tokens, so the parts cannot be listed from the shell.
The web UI still works. Procedure that worked:

1. Open the folder in a browser session (`https://gofile.io/d/<id>`), click
   **Download**, and read the `store*.gofile.io/download/web/<fileId>/<name>` URL
   from the network log.
2. Download that URL with the browser's `accountToken` cookie:
   `curl -b "accountToken=<token>" -A "Mozilla/5.0" -o part-00 "<store URL>"`.
   Without the cookie the store answers 302 back to the page.
3. `cat part-00 part-01 part-02 part-03 > checkpoint.tar.zst`, then decompress with
   Python `zstandard` (`pip3 install --break-system-packages zstandard`) — `zstd`
   is not installed — and untar with `tarfile.extractall(filter='data')`.

Extracted tree: 29,990 entries, 5,051,640,496 B. Recovery directory in this
session: `/tmp/ckpt` (outside git). It contains `ppc/` (617 generated units, 455 MB),
`build-android/` (warm CMake/Ninja tree), `prebuilt/arm64-v8a/libpes17.so`,
`android/` incl. the then-packaged APK, `gradle-home/`, `pes/default.xex`.

**Checkpoint artifacts, verified by hash:**

| Artifact | Bytes | sha256 |
| --- | --- | --- |
| `prebuilt/arm64-v8a/libpes17.so` (unstripped) | 375,164,952 | `ae13f60707cfbf7193eec3d89678fe90fc095a1fd7892de75dff1dfc3b9528f0` |
| `android/.../stripDebugDebugSymbols/.../libpes17.so` (packaged) | 104,543,832 | `2180e96727ea1b0636cdfacdc4ec41cf56f59fc0e2ca654f168a83d436d79383` |
| packaged APK from the checkpoint (`app-debug.apk`) | 50,549,043 | `d252988a68072ba9eb3dcaf3060077cd177fc6f16f20fe62c8e141a52b6d8e79` |
| checkpoint `CHECKPOINT.json` git HEAD | — | `eae35bd…` (two commits behind the then-current `ef2154f`) |

So the previous session **had** completed a full native compile and packaging: the
checkpoint's library and APK are real and match its report.

### Rebuilding in the warm tree — a path trap

`build-android/CMakeCache.txt` and every file in the tree record the build directory
of a **different chat** (`/workspace/chats/d2c2d968507f83b845796795`, home
`/workspace/homes/d2c2d968507f83b845796795`). Ninja therefore rebuilds everything and
fails on stale absolute paths. What worked here (do the same after a restore):

```
cd <extract>/build-android
grep -rl '/workspace/chats/d2c2d968507f83b845796795' . | xargs sed -i 's#/workspace/chats/d2c2d968507f83b845796795#<extract>#g'
grep -rl '/workspace/homes/d2c2d968507f83b845796795' . | xargs \
  sed -i 's#/workspace/homes/d2c2d968507f83b845796795#<current home>#g'
# drop the "build build.ninja: RERUN_CMAKE" and VERIFY_GLOBS edges so a CMake
# regeneration cannot rewrite paths again; delete .ninja_deps so depfiles from the
# other path are not consulted.
```

Then `ninja -C build-android -j2 pes17` recompiles all 862 targets (source mtimes are
newer than the archive's objects) — on 2 cores that is ~35–40 minutes.

---

## 4. What this session changed (source, committed)

### A. BC texture fallback — Auto / Off / On (persistent)

* `runtime/gpu/vulkan/bc_decoder.h/.cpp`: new `vk::bc::BcFallback { kAuto, kOff, kOn }`
  and `FallbackMode()`, read once from `PES17_BC_FALLBACK` (`auto|off|on|1|0|true|false`,
  anything else warns and means auto).
* `runtime/gpu/vulkan/texture_cache.cpp` — `DecodeInSoftware()`:
  * `on`: every BC1–BC5 texture goes through the software decoder;
  * `off`: the driver samples every format it really supports; a format it does
    **not** support is still decoded (there is no hardware path, and binding one
    draws black);
  * `auto` (default): unchanged behaviour — the per-format
    `vkGetPhysicalDeviceFormatProperties` probe (`pipeline.cpp`, `g.bcSampled[5]`)
    decides, plus the Snapdragon workaround.
  The decoder, channel order and alpha handling are the same in all three modes, so
  the picture does not change with the switch — only speed and memory.
* Android: `Prefs.bcFallback` (`BC_AUTO/BC_OFF/BC_ON`), a RadioGroup
  (`bc_fallback_auto/off/on`) in `activity_settings.xml` wired in `SettingsActivity`,
  strings `bc_fallback_*`, and `GameActivity.applyOptions()` always sends
  `PES17_BC_FALLBACK=auto|off|on`.

### B. Genuine fractional internal resolutions

* `renderer_state.h`: `State::scale` is now `float`; `HostCoord` computes
  `lround(guest * surfaceScale * g.scale)` for every coordinate and extent, so
  targets, viewports, scissors, resolve rectangles and depth-bias slope all derive
  from the same product.
* `renderer.cpp`: `PES17_SCALE` is read with `env::Real`, rounded to the quarter
  steps 0.5…3.0 (0.5, 0.75, 1, 1.25, 1.5, 1.75, 2, 2.5, 3), lowered while
  `4096 * scale` exceeds `maxImageDimension2D`; `presentWidth/Height` are
  `lround(1280/720 * scale)`; the present images are created from the 1280×720 base
  so `MakeImage` applies the multiplier; the scene-scale path stays 1x-only.
* `renderer_resolve.cpp`, `shader_translator.h/.cpp`: float comparisons and a float
  scale parameter (the translator only passes the factor through the push constant,
  so shaders need nothing different).
* Android: `Prefs.renderScale` is a `Float` with `RENDER_SCALES`
  (`0.5, 0.75, 1, 1.25, 1.5, 1.75, 2, 2.5, 3`), `renderScaleStep` for the slider,
  legacy whole-number key still read; settings slider, the pause-menu
  `QuickGraphics` sheet and its relaunch extras use the step; `GameActivity` sends
  `PES17_SCALE=%.2f`; `CaptureSession` and the strings show `0.75x`, `1x`, `2.5x`.

The 0.5x and 1.5x “black texture” cases were unreachable before (the int scale
clamped them away). They now go through the same rounding path as every other step;
**this is reasoning, not an observed fix** — see §11.

---

## 5. Authoritative engine reference (APK)

The release named in the brief does **not** exist in `tinysmall-bit/pes2018-recomp`:
that repository has **no releases and no tags** (GitHub API returns empty lists), and
`/releases/tags/0.3.0` is 404. The asset does exist in the upstream repository
`sharifhidayatulloh/pes2018-recomp`, tag `0.3.3-rc1`:

* `PES2018-recomp-0.3.3-rc1.apk`, 42,632,042 B,
  sha256 `433a61108733c29617c7a34e46ee75a4f6202b9ac2449d8eb4caf2b55ea45ed9` —
  **matches the reported hash exactly** (VERIFIED).
* Its native libraries: `lib/arm64-v8a/libpes17.so` 105,536,952 B,
  `libc++_shared.so` 1,253,544 B, `libarchive-jni.so` 2,031,592 B. Binary only —
  no source.

The update checker in the app points at
`https://api.github.com/repos/tinysmall-bit/pes2018-recomp/releases?per_page=10`
(verified in `UpdateFeed.kt`), which today returns `[]`; the checker therefore finds
no update. Releases must be created in this repository for the checker to offer
anything.

---

## 6. PES 2017 Android reference port (features only)

* `PES2017-tfix11-halfstep.apk` — 58,744,771 B, sha256
  `5933d3a1a797eb5c696d791ac9a45545641324d77022e489430071a8a6122ef2` (**matches**;
  VERIFIED). Package `com.pes2017.recomp`, `libpes17.so` 139,510,424 B, plus the
  adrenotools hook libraries (`libhook_impl.so`, `libgsl_alloc_hook.so`,
  `libfile_redirect_hook.so`, `libmain_hook.so`).
* It carries no `values-in` / `values-ar` resources (only AppCompat's `-ldrtl`
  drawables), so it is **not** a source of Indonesian/Arabic translations.
* Its classes are the same family as this app's (`ControlLayout`, `ControlEditPanel`,
  `ControlsEditorActivity`, `InstallActivity`-style flows, `FileBrowserActivity`,
  `UpdateCheck`, `DriverStore`, `BuiltinLayout`, `ControlTheme`). This repository's
  Android app already implements the requested PES 2017 workflows: install from ISO
  and from an extracted folder (`GameSources.kt`, `nativeInstall`), a file browser
  (`FileBrowserActivity`), storage permission handling (`GameFolder`), touch
  controls with layout save/restore (`TouchOverlayView`, `ControlLayout`), Edit
  Controls (`ControlsEditorActivity`, `ControlEditPanel`), left-stick analogue
  settings and preview (`Prefs.look*`, overlay), main/pause menus, and the update
  checker. **There is no missing PES 2017 installer or touch-control subsystem to
  port** — what remains is translation, theme and verification (§9).

---

## 7. Build result this session (VERIFIED)

Toolchain actually available here (different from the previous session's report):
**2 cores, 4 GB RAM, 10 GB `/tmp`, 8 GB workspace**. Installed into `/tmp/tools`:
JDK 17 (Adoptium), Android SDK platform-35 + build-tools 35.0.0, NDK r28c
(28.2.13676358), pip `cmake` 4.5.1 and `ninja`; Gradle 8.11.1 from the checkpoint's
`gradle-home`, `GRADLE_USER_HOME=<extract>/gradle-home`.

Native: all 862 targets built, `libpes17.so` linked for `arm64-v8a`, build type
Release (`-O2 -DNDEBUG`, `-march=armv8-a -moutline-atomics`, Android API 26).

| Artifact | Bytes | sha256 |
| --- | --- | --- |
| `build-android/libpes17.so` (unstripped) | 376,683,848 | `a932095c83825ba1d6e101db563371406a39037432aebc13f3309ad772be4132` |
| `prebuilt-new/arm64-v8a/libpes17.so` (llvm-strip --strip-unneeded) | 104,544,376 | `301aab9bf249c6843071d36575b200eca4eb2434bc30b9d8efa365fb8f1ca6e4` |
| `prebuilt-new/arm64-v8a/libc++_shared.so` (NDK, stripped) | 1,253,544 | `cd61762848882a16c8244c964a6f396c0caa0b440588a210ce9cc4ab0e6d9f0c` |

`tools/verify_android_libs.sh`: “LOAD segments are 16 KB aligned” (exit 0).

APK (`:app:assembleDebug -PprebuiltNative=<extract>/prebuilt-new`):

* `PES2018-recomp-0.3.3-rc1-ef2154f.apk` — 50,029,527 B,
  sha256 `846476be4fd929b449bb6d3b45c69ed4dc3715c6b408715aec28090775602331`,
  md5 `f66695879bb27c05b616731c3a642b38`
* badging: `com.pes2018.recomp`, versionCode **27**, versionName `0.3.3-rc1 (local)`,
  minSdk 26, targetSdk 35, arm64-v8a only
* packaged native libraries (hashes read back out of the APK): `libpes17.so`
  `301aab9b…` (the library built here), `libc++_shared.so` `cd617628…`,
  `libarchive-jni.so` `92332de4…`
* `zipalign -c -P 16 4`: native libraries are 16 KB zip-aligned
* Uploaded to GoFile: **https://gofile.io/d/UApOSQqB** (server receipt size
  50,029,527, md5 `f66695879bb27c05b616731c3a642b38` — matches the local file).
  Locally: `release/apk/PES2018-recomp-0.3.3-rc1-ef2154f.apk`.

Not done: a **release** (minified) build; no signing key was supplied, so this is the
debug-signed APK the previous session also shipped. versionCode is unchanged at 27,
so it will not install over an installed 0.3.3-rc1 (build 27) — uninstall first, or
bump `versionCode` before publishing.

---

## 8. Host tests (VERIFIED)

```
VK=<ndk>/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
mkdir -p /tmp/vkinc && cp -r $VK/vulkan $VK/vk_video /tmp/vkinc/
cmake -S tests -B build-tests -G Ninja -DCMAKE_CXX_FLAGS="-I/tmp/vkinc"
cmake --build build-tests -j2 && ctest --test-dir build-tests --output-on-failure
```

Result: **8 of 9 pass** (durable, bc, volume, version, xmp, texture-store,
skipped-keys, dynamic-scale). `log` fails with “the line keeps its level marker”
(19 checks, 1 failure) — the same pre-existing failure the previous session
recorded; it is unrelated to this session's changes (nothing here touches
`runtime/log.h`). Pointing the compiler at the NDK's whole `sysroot/usr/include`
breaks the host build (`__errno`), hence the two copied header directories.

---

## 9. Remaining work

1. **Verify the new rendering on a real device** (no device, emulator or adb here):
   BC fallback Off/On/Auto on Adreno and Mali, and 0.5x / 0.75x / 1.25x / 1.5x /
   1.75x pictures. The 0.5x/1.5x black-texture reports can only be closed by
   looking at a phone.
2. **Indonesian and Arabic translations.** No `values-in` or `values-ar` exists.
   498 strings in `values/strings.xml` plus `strings_import.xml` (23),
   `strings_storage.xml` (42), `strings_diagnostics.xml` (21). `supportsRtl="true"`
   is already set in the manifest; check programmatic layouts (`MainActivity`,
   `SettingsActivity`, `TouchOverlayView`) for anything that assumes LTR, and mirror
   the settings/pause layouts where needed. Keep `%1$s`-style placeholders intact.
3. **Crystal Blue theme** across the app (colours live in `values/colors.xml`,
   themes in `values/themes.xml`). Note there are two launcher layouts:
   `res/layout/activity_main.xml` and `res/layout-port/activity_main.xml`.
4. **About page**: the repository URL text the previous handover flagged is still in
   `res/layout-port/activity_main.xml` and `res/layout/activity_about.xml`; remove
   those nodes if the requirement “no repository link” still stands.
5. **Releases for the update checker**: `tinysmall-bit/pes2018-recomp` has none, so
   “Check for Update” finds nothing. Create a release (asset name
   `PES2018-recomp-<tag>.apk`) and/or bump `versionCode`.
6. Optional: rebuild the **release** variant with a signing key
   (`PES17_KEYSTORE`, `PES17_KEYSTORE_PASSWORD`, `PES17_KEY_ALIAS`,
   `PES17_KEY_PASSWORD`) and `PES17_VERSION_CODE`/`PES17_VERSION_NAME`.

---

## 10. Environment and exact commands

```
# toolchains (all outside the repo, must be reinstalled after an archive restore)
/tmp/tools/jdk            JDK 17
/tmp/tools/sdk            platform-35, build-tools 35.0.0, platform-tools
/tmp/tools/android-ndk-r28c
pip3 install --break-system-packages cmake ninja zstandard

# native, in the recovered tree
cd <extract>
cmake -S . -B build-android -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=/tmp/tools/android-ndk-r28c/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 -DANDROID_STL=c++_shared \
  -DPES17_DIAGNOSTICS=OFF -DPES17_USE_SDL=OFF -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG"          # fresh configure does NOT reuse the warm objects
ninja -C build-android -j2 pes17
ANDROID_NDK_ROOT=/tmp/tools/android-ndk-r28c tools/verify_android_libs.sh build-android/libpes17.so

# APK
echo "sdk.dir=/tmp/tools/sdk" > android/local.properties
cd android && GRADLE_USER_HOME=<extract>/gradle-home JAVA_HOME=/tmp/tools/jdk \
  bash gradlew --no-daemon -Dorg.gradle.jvmargs=-Xmx1600m \
  :app:assembleDebug -PprebuiltNative=<extract>/prebuilt-new
```

`gradlew` is not executable — invoke it through `bash`. A 1.5 GB Gradle heap died
while a native build ran concurrently; keep them serial. `-PprebuiltNative=<dir>`
packages `<dir>/arm64-v8a/*.so` instead of compiling the 1,600 generated units, and
**the directory must contain `libc++_shared.so`** as well as `libpes17.so` (the
checkpoint's `prebuilt/` had only the latter; take the NDK's
`sysroot/usr/lib/aarch64-linux-android/libc++_shared.so` and strip it).

---

## 11. Known limits of this handover

* No device, emulator or adb exists in this workspace. Nothing in §4 has been run;
  it compiled and linked, and the APK contains it. Whether 0.75x/1.25x/1.75x draw
  correctly, and whether BC fallback Off/On improves a phone, is **unverified**.
* The four checkpoint parts were deleted from `/tmp` after extraction to keep the
  8 GB disk usable through the native link; their sizes and MD5s are in §3 and they
  remain re-downloadable through the procedure described there.
* The recovered tree lives in `/tmp/ckpt`, which is not archived. It can be rebuilt
  from the repository plus `default.xex`, at the cost of the ~40-minute compile.
* `versionCode` is still 27 and the APK is debug-signed; see §7.

---

## 12. Session 2 (after `01f48b5`): the black surfaces, translations, Crystal Blue

Starting state verified: branch `freebuff/47aef0d8cfb8e696f32f7ce8` (== `fixv8.2`),
HEAD `01f48b5d3b60072cce792c640f2699213c5bd984`, clean tree, remote equal. The warm
tree at `/tmp/ckpt` and the toolchains at `/tmp/tools` were still present, and the
checkpoint library from §3 still hashed `ae13f607…`.

Commits from this session: **`7092f98`** (renderer, tests, resources, palette,
versionCode 28) — pushed to `fixv8.2` — and the documentation commit that carries
this section.

### 12.1 The black-texture root causes (source-level, with the code as evidence)

Two independent defects, one per side of 1x:

1. **Above 1x — a surface that did not fit the device's largest image.**
   `EnsureTarget` clamped a guest target to 2048 x 4096 of the *title's* pixels and
   `MakeImage` then created `round(guest * target.scale * g.scale)`. Nothing
   clamped the product. PES 2018's crowd atlas is 128 x 3328 guest rows
   (`renderer_draw.cpp`, the comment on `maxAllowedHeight`); at 1.5x that is 4992
   rows, `vkCreateImage` refuses an extent above `maxImageDimension2D` (4096 on
   every Mali/Adreno part that reports 4096), the image stays null, `EnsureTarget`
   returns null and the draw is skipped — a black surface, and every fetch of its
   resolve copy is black with it. 1x and 2x on a 8192-pixel device stay inside the
   limit, which is why only some scales showed it.
   Fixed by `runtime/gpu/vulkan/render_scale.h`:
   `FitSurfaceScale(width, height, wanted, frameScale, limit)` steps a surface's own
   scale down by quarter steps until `round(guest * scale * frameScale)` fits. The
   3328-row atlas at 1.5x on a 4096 device becomes 0.75 (3744 rows), drawn whole at
   a lower resolution rather than not drawn. `renderer_targets.cpp` applies it and
   logs a line when it lowers a scale.
2. **Below 1x — a resolve copy bound without its guest-size factor.**
   `renderer_draw.cpp` marked a slot "scaled" only when `g.scale > 1 || copy scale
   != 1`, with the comment "only a copy whose image is not the title's size". Below
   1x the copies *are* smaller than the title's size (a 640x360 copy at 0.5x), so
   they were not marked, and `shader_translator.cpp`'s `GuestSize` multiplied their
   size by 1 instead of `1/(0.5)`. The shader then computed half-texel offsets,
   clamps and unnormalised coordinates against 640x360 while the title meant
   1280x720: textures came out wrong, and with clamp addressing, black. Now the
   condition is `g.scale != 1.0f || copy scale != 1.0f`.

The two failures do **not** share a cause; the first is an allocation limit and the
second a shader uniform.

Evidence for each is the code path above plus the new `render-scale` check, which
reproduces the atlas case numerically. **No device was available, so neither fix has
been seen rendering.** The exact missing evidence is a Vulkan capture on a
4096-pixel phone: `renderer: a 128x3328 surface at 1.5x is 192x4992, over this
device's 4096-pixel images; drawing it at 0.75x` in the log at 1.5x, and the crowd
and pitch textures drawn rather than black. At 0.5x, the same log should show no
allocation fallback and textures should sample normally.

### 12.2 Fractional resolutions — the path, end to end

| Stage | Where | State |
| --- | --- | --- |
| Settings label and slider | `SettingsActivity.kt`, `activity_settings.xml`, `Prefs.RENDER_SCALES` | nine steps, 0.5…3, labels `0.5x…3x` |
| Saved preference | `Prefs.renderScale` (Float), `renderScaleStep` | persisted; a legacy whole-number key is still read |
| Pause-menu sheet | `QuickGraphics.kt` | step index, relaunch extras |
| Native hand-off | `GameActivity.applyOptions()` → `PES17_SCALE=%.2f` | one writer |
| Parse and fit | `renderer.cpp` → `vk::scale::Snap`, `FitFrameScale` | quarter steps; frame lowered only if the present image would not fit |
| Present images | `renderer.cpp` (`1280x720` base, `MakeImage` multiplies) → `presentWidth/Height` | exact sizes: 640x360, 960x540, 1280x720, 1600x900, 1920x1080, 2240x1260, 2560x1440, 3200x1800, 3840x2160 |
| Targets | `EnsureTarget` → `FittedScale` | fits the device's limit per surface |
| Coordinates | `HostCoord`/`HostOf`/`Scaled` | one rounding of `guest * surface * frame` |

Automated: `tests/render_scale_test.cpp` (45 checks) covers the nine present sizes,
`Snap` (below/above range, NaN), `FitFrameScale` at 2048/4096/16384, the atlas at 1.5x
on 4096 (0.75, 3744 rows) and 8192 (kept), a 2048-square at 2.5x, the exact-ratio
path below 0.5, and the scene-scale product. Unverified on hardware: what the nine
sizes actually look like.

### 12.3 BC fallback — what the three modes do

Unchanged this session (implemented in `01f48b5`), re-read to confirm the wiring:
`Prefs.bcFallback` → `GameActivity` → `PES17_BC_FALLBACK=auto|off|on` →
`vk::bc::FallbackMode()` → `texture_cache.cpp`'s `DecodeInSoftware`.

* **Auto** — the per-format `vkGetPhysicalDeviceFormatProperties` probe
  (`pipeline.cpp`, `g.bcSampled[]`, plus the Qualcomm workaround) decides: hardware
  sampling where the driver really supports the format, software decode where not.
* **On** — always decode BC1–BC5 in software, upload as RGBA8 (or ASTC where the
  device samples it), lighter on the GPU sampler, heavier in memory.
* **Off** — hardware sampling for every format the device supports; a format it does
  not support is still decoded, because there is no other path and binding an
  unsupported format samples black. This is the "mandatory compatibility path" and
  is documented in the settings hint (`bc_fallback_hint`), which states that the
  picture is identical in all three and only speed and memory change.

BC1–BC5 semantics (alpha, channel order, mip levels, upload format, cache keys and
lifetime) are the decoder's, unchanged by the switch; `bc` and `texture-store` host
checks pass.

### 12.4 ARMv8.0 / older Mali and Cortex-A53

The report "CPU lacks LSE atomics, ARMv8.2-A is required" is the signature of an
`-march=armv8.2-a` build emitting unguarded LSE. The current build is not that:

* `CMakeLists.txt`: `PES_ARMV82` defaults **OFF**, and the default is
  `-march=armv8-a -moutline-atomics` (`docs/RECOMP_RESEARCH.md` had this backwards
  and is corrected).
* The linked `libpes17.so` (unstripped) contains compiler-rt's dispatch:
  `__aarch64_cas1_acq_rel`, `__aarch64_cas4_acq_rel`, `__aarch64_cas4_relax`,
  `__aarch64_cas8_acq_rel` and the byte `__aarch64_have_lse_atomics` (VERIFIED with
  `llvm-nm`). Every atomic goes through one of those helpers, which branch on that
  byte, set once from `AT_HWCAP` at load, between an LSE instruction and the
  `ldaxr`/`stlxr` loop.
* A full disassembly of the shipped (stripped) library was searched for every LSE
  mnemonic (`casal`, `cas`, `swp`, `ldadd`, `ldset`, `ldclr`, `ldeor`, `ldapr`):
  **seven matches, all at 0x6120570-0x6120770, inside the compiler-rt helper
  region that starts at 0x6120110 and behind the hwcap byte. Nothing else in the
  library uses an ARMv8.1 instruction.** (VERIFIED)
* `NativeBridge.kt` does not gate loading on CPU features; it logs which atomic path
  the core will take.
* `libc++_shared.so` from NDK r28c is built the same way: its two LSE instructions
  sit behind `__aarch64_have_lse_atomics` (`binaries scanned: 2 matches, both
  guarded`, VERIFIED by disassembly).
* `libarchive-jni.so` is unchanged from the earlier verified build.

So one library loads on ARMv8.0 and uses LSE on a core that has it, with no second
variant and no downgrade of the fast path. **Not verified:** an actual cold start on
a Cortex-A53 or an ARMv8.0 Mali device; the evidence is static.

### 12.5 Indonesian and Arabic

`res/values-in/` and `res/values-ar/` each carry all four string files with **587
entries, exactly the keys of `values/`** (503 + 30 + 11 + 7; checked by a script that
compares key sets, and both trees parse as XML). The APK contains 587 `(in)` and 587
`(ar)` configuration entries (`aapt2 dump resources`). Technical names are kept
(PES 2018, Turnip, Adreno, Vulkan, FSR, HUD, CPK, DpFileList, default.xex,
SYSTEM00000000, platform names, the MIT text).

Arabic RTL: `supportsRtl="true"` was already set and all layouts use start/end
padding and margins, so mirroring is the system's. Not verified: how the mirrored
launcher, settings tabs and the in-game overlay actually look on a phone; the pause
menu and pad editor use fixed positions inside a custom view, which is where an RTL
review should start.

### 12.6 Crystal Blue

The palette is the same set of colour names the layouts already use, re-valued in
`values/colors.xml`, so every screen, dialog, settings row, badge and in-game overlay
follows: frosted ice page and panels (#F2FAFF), crystal navy type and band
(#073B66), crystal blue controls (#0288D1), cyan accent (#00A6C9), gold highlight
kept (#EDBB00). The hardcoded colours in the fifteen drawables were recoloured with
the same mapping (navy gradients, section bars, the selected-entry band, the
cursor), and the two themes' accents now point at `pes_crystal`. Red (#DC0014) is
now used **only** for danger and warning text and the danger button, so destructive
actions still read as destructive.

### 12.7 Tests

```
cmake -S tests -B /tmp/bt2 -G Ninja -DCMAKE_CXX_FLAGS="-I/tmp/vkinc"
cmake --build /tmp/bt2 -j4 && ctest --test-dir /tmp/bt2 --output-on-failure
```

**10 of 10 pass** (durable, log, bc, volume, version, xmp, texture-store,
skipped-keys, render-scale, dynamic-scale).

The `log` failure was real and was the test's own: it asserted a line *begins* with
`[w] `, while `log.h` has documented the timestamp and boot-time stamps in front of
the marker since the format was written (`%s%s%s\n` with `Stamp()` first). The check
now asserts the marker is present and in front of the message — the property the
line's readers rely on — and is not weakened to "contains". The test file's history
(`ff297bd`) shows it was written against an earlier format; it is not related to the
renderer changes.

### 12.8 Build, environment, artifacts (VERIFIED)

This runner: **4 cores, 8 GB RAM, 10 GB `/tmp`**. NDK r28c, JDK 17 and SDK 35 in
`/tmp/tools` as in §10. The warm tree still needed a full recompile because the
dependency database had been lost in the path rewrite: 704 targets, `ninja -C
build-android -j4 pes17`, exit 0.

| Artifact | Bytes | sha256 |
| --- | --- | --- |
| `build-android/libpes17.so` (unstripped) | 376,689,440 | `248cc790431ef1f2a211babcc2828fd032a5384d40951f81beb33bfe3dc32e02` |
| `prebuilt-new/arm64-v8a/libpes17.so` (stripped) | 104,545,048 | `ffde71197c1c3fe11e31b729444f89b4bed84e78610d417fc72f5551e70dc682` |
| `prebuilt-new/arm64-v8a/libc++_shared.so` | 1,253,544 | `cd61762848882a16c8244c964a6f396c0caa0b440588a210ce9cc4ab0e6d9f0c` |

`tools/verify_android_libs.sh`: LOAD segments 16 KB aligned, exit 0.

APK `PES2018-recomp-0.3.4-rc1-28.apk`:

* 50,120,671 B, sha256 `176e3221c1f6c007f0524eeb2e42dc5c8a55f61f2c4d7fa2be2a83885330a2bc`,
  md5 `fbda421f4cd300b34ddfc05982393c4a`
* `com.pes2018.recomp`, **versionCode 28**, versionName `0.3.4-rc1 (local)`, minSdk 26,
  targetSdk 35, arm64-v8a only
* packaged `libpes17.so` `ffde7119…`, `libc++_shared.so` `cd617628…`,
  `libarchive-jni.so` `92332de4…` — read back out of the APK and equal to the build
* 16 KB zip-aligned native libraries
* GoFile: **https://gofile.io/d/PoXDIC9G** (receipt size and md5 match the local file)
* local copy: `release/apk/PES2018-recomp-0.3.4-rc1-28.apk`

**Installation over 0.3.3-rc1 (build 27):** an in-place update keeps the app's data
and settings, and both halves of the requirement are now satisfied.

* versionCode is **28** (was 27), so the "at or below the installed one" refusal no
  longer applies.
* The signing certificates are **identical**: `apksigner verify --print-certs` on
  both APKs reports `CN=Android Debug`,
  SHA-256 `0b20eeb499df79d938a384dc215fbd102e7a31612f2da324064a63157885a164`. The
  debug keystore lives in the build home and survived with the checkpoint, so the
  two APKs were signed by the same key. (VERIFIED on the files, not on a phone:
  `adb install -r` itself was not run — no device.)

This holds only while the debug keystore is the same one. An APK built on another
machine, or after that keystore is lost, needs an uninstall (which deletes app data)
or a rebuild signed from one keystore. A release-signed APK was neither requested nor
built.

### 12.9 What is still not done

* Rendering at the nine scales, the BC modes and the crowd at 1.5x have **not been
  seen** on a device. The diagnostics to look for are quoted in §12.1.
* Arabic mirroring of the pause menu and the pad editor, and Indonesian/Arabic text
  fitting in narrow layouts, are unchecked visually.
* No performance measurements: no device, so no FPS, frame times, 1 % lows, CPU/GPU
  use, memory, temperature or battery numbers. Frame pacing, the caches, thread
  behaviour and the defaults were not touched by this session's code.
* Mali: nothing is claimed. The library's requirements are established statically
  (§12.4); loading it on a Mali GPU is the missing evidence.
