# PS4 Theme Studio Mobile 0.3.2 — etapa 4 VAGp/HEVAG estéreo + UI

- Añadido convertidor MP3 → VAGp v2.1/HEVAG estéreo para los sonidos de navegación.
- El convertidor admite selección múltiple y conversión por lotes; mantiene la biblioteca VAG Navigation separada.
- Se usa `MediaCodec` para MP3 → PCM16; el motor nativo remuestrea a 48 kHz y codifica los dos canales independientemente.
- Mono de entrada se duplica a dual-mono; estéreo conserva L/R.
- La estructura de salida se ajusta a las tres referencias reales de Slime Rancher: un frame inicial vacío, audio HEVAG intercalado por bloques de 16 bytes, el flag 1 en el último bloque codificado (conservando sus datos) y un único bloque terminal flag 7 por canal.
- Se corrige el validador Kotlin para comprobar VAGp estéreo, interleave, marcadores y tamaño total.
- Se renueva el inicio con tarjetas y accesos diferentes para KVAG Music Theme y VAGp Navigation.
- KVAG/IMA SSI y ATRAC9 no se modifican.

## Pruebas host

- KVAG encoder self-test: PASS.
- KVAG encode/decode round-trip: PASS.
- VAGp v2.1 HEVAG estéreo self-test: PASS.
- Compilación JNI/C++ host con warnings como errors: PASS.
- Símbolos JNI KVAG y VAGp exportados: PASS.
- Tres referencias VAGp Slime Rancher inspeccionadas en cuanto a header, canales, interleave, frame count y cierre: PASS.

## Pendiente

Build NDK ARM64 en CoGo, build APK, instalación Android, carga real JNI, conversión con `MediaCodec` y prueba de los tres VAGp en PS4 física.
