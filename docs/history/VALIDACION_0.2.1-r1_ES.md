# Validación de PS4 Theme Studio Mobile 0.2.1-r1

Corrección aplicada a partir del error reportado por Code on the Go:

- `HorizontalScrollView` no expone la propiedad Kotlin `fillViewport`; la propiedad sintética correcta es `isFillViewport`, reflejando `isFillViewport()` / `setFillViewport(boolean)` de Android.
- Se corrigió la asignación a `isFillViewport = false`.
- Se conservaron las funciones de la vista previa Modded Warfare, la selección táctil de recursos, los metadatos de identidad y la ruta `Download/Themes Files`.

El verificador estático `tools/verify_0_2_1.py` comprueba esos aspectos. No se afirma una compilación real en este entorno: ejecutar `:app:assembleDebug` en Code on the Go sigue siendo la validación final.
