# PS4 Theme Studio Mobile 1.02

**Create static PlayStation 4 themes directly on Android and build the theme PKG on the device itself.** A PC is not required for the intended creation workflow.

PS4 Theme Studio Mobile brings together a theme editor, project management, visual assets and audio tools, alongside a native engine for building PS4 theme packages. The project is intended for users working from Android phones.

## Features

- Create and edit static PS4 theme projects.
- Import and organize backgrounds, icons and theme assets.
- Scale pixel art with nearest-neighbour filtering, avoiding blurry interpolation.
- Generate the PS4 theme directory structure and PKG package on Android.
- Audio tools with separate profiles: KVAG for music and VAGp for navigation sounds; ATRAC9 conversion is available through its corresponding engine.
- In-app theme preview.
- Manual refresh controls for the theme list and the KVAG/VAGp audio libraries after folders are changed outside the app.
- The home library lists editable projects with a valid PS4 Theme Studio Mobile `project.json`; a theme folder extracted from a PKG is not automatically imported as an editable project.
- Localized interface and local workflow; no web service is required to create a project.

## Project status and scope

Project version: **1.02** (`versionCode` 18). The current scope is **static themes**. Research into dynamic themes, video, GIFs and cinematic overlays is paused; these are not advertised as available features.

Version 1.02 integrates the LibAtrac9 (MIT) decoder to create WAV previews from ATRAC9 files, fixes variable-size frame handling, and improves image cropping, pixel-art scaling and memory protection. See [RELEASE_1.02_ES.md](RELEASE_1.02_ES.md). SDK, NDK, Clang compiler and sysroot paths vary by device and host operating system; see [BUILDING_EN.md](BUILDING_EN.md) for setup instructions. The presence of a PKG-generation engine does not imply official Sony certification. Test generated packages in a compatible environment and keep backups.

## Build

See **[BUILDING_EN.md](BUILDING_EN.md)** for the required tools, SDK/NDK configuration and complete build steps. In short, from the project root, configure the actual paths for your installation, locate `clang++` and its sysroot inside the NDK, and export `CXX` and `SYS` before running:

```bash
export GRADLE_USER_HOME="$HOME/.gradle"
bash gradlew --stop
bash gradlew --no-daemon --project-cache-dir "$HOME/.gradle/project-cache-ps4-theme-studio-1.02" assembleDebug
```

In AndroidIDE, these private-storage paths prevent Gradle from writing its cache inside `/storage/emulated/0/Download`. If you see `I/O error` in `.gradle/.../executionHistory.bin`, use this procedure and see the troubleshooting section in the build guide.

Debug APK: `app/build/outputs/apk/debug/app-debug.apk`.

## Third-party code and attributions

The project uses or references third-party work, including **PS5 AT9 Converter**, **LibAtrac9**, **vgmstream**, **huntdown-vita**, **LibOrbisPkg** and **pkg-extractor-android**. Their functions, links and licenses are documented in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md); applicable full license texts are located in `audio-engine/` and `LICENSES/`. Assets recovered from the former **PS4 Theme Creator v1.3** are identified separately; permission to redistribute them has not been verified.

## Credits for third-party visual assets and trademarks

Some visual assets included in this project originate from the former **PS4 Theme Creator v1.3** or are based on visual elements associated with the PlayStation 4 interface. These include backgrounds recreating the style of PS4 backgrounds, icons representing console features and applications, and the original program's logo.

Credit and thanks are given to the original creators of these assets and to the creator of **PS4 Theme Creator**. These elements are retained for their usefulness as reference and customization resources in a community tool. **They are not presented as original creations of PS4 Theme Studio Mobile, and no ownership of them is claimed.**

Their inclusion and this acknowledgment do not mean that these assets are covered by an open license, nor do they replace permission from their rights holders where such permission is required. No express license authorizing their redistribution has been verified. Rights to the original assets, names, logos, icons and trademarks remain with their respective owners. If you are a rights holder and believe any of these materials should be modified or removed, please contact the repository maintainer so the matter can be reviewed.

**PS4 Theme Studio Mobile is an independent, unofficial project.** It is not affiliated with, sponsored by or endorsed by Sony Interactive Entertainment. “PlayStation” and “PS4”, along with their logos and trademarks, belong to their respective owners.

## Licenses

No single license is declared for every file in this repository because it contains components under different licenses as well as assets whose provenance/license has not been confirmed. Read [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and retain all included notices before redistributing or modifying the project.

## Main project structure

- `app/` — Android application, resources, Kotlin/Java code, JNI and ARM64 libraries.
- `audio-engine/` — source code, notices and validation for the ATRAC9/KVAG encoder.
- `tests/` — tests and native build scripts.
- `tools/` — project validation tools.
- `docs/` — technical documentation and development history.

---

**Documentación en español:** [README.md](README.md) · [Instrucciones de compilación (español)](BUILDING_ES.md)
