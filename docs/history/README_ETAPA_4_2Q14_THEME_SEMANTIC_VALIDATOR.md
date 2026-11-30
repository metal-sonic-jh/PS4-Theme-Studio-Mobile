# Etapa 4.2Q14 — Static Theme Semantic Validator

Adds a C++17 semantic validator for the static theme project. The runner first executes the existing Q13 inner-PFS validator, establishing that the project files match the real inner PFS byte-for-byte. Only then does it validate semantic content:

- `theme.xml`: required fields, format version, boolean, label, ARGB color values, and rejection of DTD/entity/script constructs.
- PNG assets: signature, chunk bounds, CRC32 for every chunk, IHDR profile, IDAT/IEND, and no trailing bytes.
- Theme-specific image dimensions: 1920x1080 backgrounds/preview/PIC1, 512x512 icon0 and standard content icons, 660x660 `_4k` icons, and the known party icon sizes.
- `sound/bgm_home.at9`: RIFF/WAVE length and chunk structure, extensible stereo ATRAC9 subtype GUID, 48 kHz profile, block alignment, and nonempty data.

No audio conversion code, PKG builder, JNI, or Gradle files are modified.

## Android ARM64

Apply this patch from the project root. Q13 source files must already be installed from the previous stage.

```bash
unzip -o "/storage/emulated/0/Download/PS4_Theme_Studio_ETAPA_4_2Q14_THEME_SEMANTIC_VALIDATOR_PATCH.zip" -d .
export NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
export SYS="$NDK/sysroot"
export CXX="$NDK/bin/clang++"
THEME_ROOT="/storage/emulated/0/Download/Themes Files/Metal sonic theme"
THEME_GP4="$THEME_ROOT/GP4"
INNER_PFS="$THEME_GP4/Metal_sonic_theme_inner.pfs" \
THEME_ROOT="$THEME_ROOT" CXX="$CXX" SYS="$SYS" \
bash tests/run_pkg_real_theme_semantic_validation.sh
```

A successful run ends with `RESULT=PASS`. This is a structural/content validation milestone, not proof of Sony retail signing, fPKG authenticity, or installation on a PS4.
