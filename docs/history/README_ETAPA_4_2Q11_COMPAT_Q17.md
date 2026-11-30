# Q11 correction — compatibility with Q17/Q18

This is a corrective overlay for the original Q11 real-project adapter. The original Q11 adapter targeted an older payload-loader API and could not compile with the Q17/Q18 code now installed in the project.

## Corrected integration

- Uses `ThemeProjectPkgPayloadReport`.
- Calls `load_theme_project_pkg_payloads(theme_root)`.
- Resolves `PARAM.SFO`, `ICON0.PNG`, and `PIC1.PNG` from `body_payloads` using their exact PKG entry IDs.
- Uses `outer_pfs_image` and verifies that the user-supplied `OUTER_PFS` path is the same file discovered in the project's `GP4` directory.
- Retains the configured PFS size limit, size-profile checks, SFO digest-input extraction, six special-entry generation, digest finalization, header finalization, and independent verification.
- The runner now links `theme_semantic_validator.cpp`, required by the Q15 source preflight.

## Apply

Extract this ZIP at the root of `PS4_Theme_Studio_Mobile_0.3.2_AUDIO_CONVERTER_ALPHA`, preserving folders and replacing the three matching files.

## Run

```bash
THEME_ROOT="/storage/emulated/0/Download/Themes Files/Metal sonic theme" \
OUTER_PFS="/storage/emulated/0/Download/Themes Files/Metal sonic theme/GP4/Metal_sonic_theme_outer.pfs" \
OUTPUT_PKG="$HOME/Metal_Sonic_Theme_Q11_DEBUG_CANDIDATE.pkg" \
CXX="$CXX" SYS="$SYS" \
bash tests/run_pkg_real_theme_project_pipeline_test.sh
```

A successful run still creates a debug fPKG candidate, not a Sony retail-signed package. It is not an installation guarantee. No audio converter source is changed.
