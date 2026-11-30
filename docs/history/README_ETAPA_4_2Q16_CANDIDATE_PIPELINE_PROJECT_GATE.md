# Etapa 4.2Q16 — Candidate Pipeline Project Gate

Q16 connects the Q15 source inspector (which requires the Q14 semantic validator) to the existing structural/digest/header candidate pipeline.

## Behavior

- `build_finalize_verify_theme_pkg_candidate_from_project(...)` runs `inspect_theme_project_source()` first.
- If source inventory or Q14 semantic validation fails, the output buffer is cleared and the candidate pipeline is never started.
- On success, source inventory and semantic counters are copied into the pipeline report, then the existing candidate pipeline runs unchanged.
- The original ungated pipeline API remains available for existing isolated fixtures/tests.

## Android ARM64 test

From the project root:

```bash
export NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
export SYS="$NDK/sysroot"
export CXX="$NDK/bin/clang++"
THEME_ROOT="/storage/emulated/0/Download/Themes Files/Metal sonic theme" \
CXX="$CXX" SYS="$SYS" \
bash tests/run_pkg_candidate_pipeline_project_gate_selftest.sh
```

The test first supplies an invalid project path and verifies that no candidate build starts and the output buffer is cleared. It then runs the gated pipeline using the existing deterministic reference fixture while validating the real theme project as the required source gate.

**Scope limitation:** this is a pipeline-gating integration test using the deterministic reference candidate fixture. It does not yet map the user's theme assets into PKG payload entries, rebuild the external PFS, or establish Sony retail signing/authenticity or PS4 installation. The deterministic fPKG header reproduction is not Sony private-key signing.
