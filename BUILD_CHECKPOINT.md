# Build checkpoint — restore instructions

This archive is a *warm* build tree: the generated guest sources, the CMake/Ninja
object files, the finished libraries and the Gradle caches are inside it, so the next
session rebuilds only what it changes instead of recompiling from scratch.

Extract it to `/workspace/chats/<chat-id>` (the archive root maps to that directory),
then read `PROJECT_HANDOVER.md` for the project state and `BUILD_CHECKPOINT.md` for
these steps.

## Layout inside the archive

```
pes/                     guest executable default.xex + extracted files
ppc/                     generated guest C++ (617 files, ~434 MB) - do not regenerate
runtime/ cmake/ config/  engine sources
build-android/           CMake + Ninja tree: CMakeCache.txt, build.ninja, every .o,
                         linked libpes17.so, ninja log/deps
build-tests/             host test build tree
android/                 app sources, Gradle build outputs (android/app/build)
tools/ tests/ docs/ launcher/ release/
prebuilt/arm64-v8a/libpes17.so   the exact built library, unstripped (375,164,952 B)
gradle-home/             Gradle caches + wrapper distributions (GRADLE_USER_HOME)
RESTORE.md               this file
```

## Toolchain that must be reinstalled (not in the archive)

The JDK, Android SDK, NDK and cmake/ninja live outside the repository and were
installed from the network. Reinstall them at the same paths:

- JDK 17 at `/tmp/tools/jdk`
- Android SDK at `/tmp/tools/sdk` (platform-35, build-tools 35.0.0)
- NDK r28c at `/tmp/tools/android-ndk-r28c` (28.2.13676358)
- `pip3 install --break-system-packages cmake ninja`
- Gradle: use the cached distribution in `gradle-home/wrapper/`, set
  `GRADLE_USER_HOME=<extract>/gradle-home`

Paths are baked into `build-android/CMakeCache.txt`, so keeping them identical is what
makes the existing `.o` files reusable. If a path differs, reconfigure CMake; the
object files then rebuild.

## Incremental native build

```
cd <extract>
cmake -S . -B build-android -G Ninja   # reuses CMakeCache.txt as-is
ninja -C build-android pes17           # only changed translation units recompile
```

`PES_ARMV82=ON` selects the old LSE-only path; the default is the ARMv8.0 baseline
(`-march=armv8-a -moutline-atomics`).

## Incremental Android build

```
cd android
echo "sdk.dir=/tmp/tools/sdk" > local.properties
bash gradlew --no-daemon :app:assembleDebug -PprebuiltNative=<extract>/prebuilt
rm -f local.properties
```

`-PprebuiltNative` ships the library from `prebuilt/arm64-v8a/` instead of whatever
`build-android/` happens to hold, which is how the packaged hash stays known.

## Known hashes at checkpoint time

- `pes/default.xex` sha256 `18d1e93ee219bd590b2558b6004b05785a36e3bcb01219ef0bcc4bab3552c5d`
- `prebuilt/arm64-v8a/libpes17.so` unstripped sha256 `ae13f607…8f0` (full value in
  `PROJECT_HANDOVER.md`), 375,164,952 B
- Git `HEAD` at packaging time: see `CHECKPOINT.json`

## Checkpoint upload (GoFile, 4 parts)

The archive is split because GoFile's guest API drops uploads above ~400 MB. Download
all four parts, then concatenate and extract:

```
cat part-00 part-01 part-02 part-03 > checkpoint.tar.zst
zstd -d checkpoint.tar.zst -o checkpoint.tar
tar -xf checkpoint.tar -C /workspace/chats/<chat-id>
# expectations: checkpoint.tar.zst is 1,543,359,220 bytes,
# sha256 24e7c536... + parts, see the table below
```

| Part | Bytes | MD5 | Link |
| --- | --- | --- | --- |
| part-00 | 419430400 | `856245cf29f1ea1a9eb6efe429ca2753` | https://gofile.io/d/k1N3AWov |
| part-01 | 419430400 | `b45f207a3a66b621d3b4e45328fc01cf` | https://gofile.io/d/x0uhMH9D |
| part-02 | 419430400 | `09fbefad31eaeb7b59fc9800686cddc6` | https://gofile.io/d/bo6rok4m |
| part-03 | 285068020 | `b617cd96b782ece1ed4bf330128498eb` | https://gofile.io/d/y5EPQZpN |

Total 1,543,359,220 bytes; the uncompressed tree is 4.73 GiB. Sizes and MD5s were
compared against GoFile's own receipt after upload and all four matched. A single-part
upload of the same file is not possible with the guest API.
