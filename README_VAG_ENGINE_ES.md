# Motor independiente MP3 -> VAG (avance inicial)

## Estado de esta entrega

Esta primera etapa incorpora la base independiente del nuevo conversor y completa el codificador del perfil musical **KVAG / IMA SSI**.

- Nueva biblioteca: `libthemevag.so` (target CMake `themevag`).
- Decodificación MP3: `Mp3PcmDecoder`, usando `MediaExtractor` + `MediaCodec` de Android y produciendo PCM16 little-endian temporal.
- Codificación KVAG: `kvag_encoder.cpp`, con cabecera de 14 bytes y payload IMA SSI compatible con el decodificador KVAG que ya existe.
- Flujo Java: `Mp3ToKvagConverter.convertMusicTheme(...)`.
- Pruebas nativas: `tests/run_vag_encoder_selftests.sh`.

`themeaudio` y su `libthemeaudio.so` no se han modificado. Tampoco se han cambiado los fuentes ATRAC9 ni el motor PKG.

## Perfil musical implementado

`MP3 -> Android MediaCodec -> PCM16 -> remuestreo/cambio de canales -> KVAG/IMA SSI`

El flujo musical produce 44.100 Hz estéreo, firma `KVAG`, payload IMA SSI con el orden de nibbles esperado por `kvag_decoder.cpp` y extensión `.vag`.

El remuestreador lineal y la conversión mono/estéreo se encuentran en el motor nuevo, no en `themeaudio`.

## Pruebas realizadas en el entorno de desarrollo

1. Self-test de cabecera y tamaños: PASS.
2. Round-trip codificador KVAG -> decodificador KVAG ya existente: PASS; MSE de una señal sintética de prueba `1.05768e-05`.
3. Compilación host de `libthemevag` con JNI: PASS.
4. MP3 Stardust decodificado a PCM16 y codificado con el motor nativo: salida de 7.730.037 bytes, cabecera `KVAG`, payload de 7.730.023 bytes, 44.100 Hz y 2 canales. El tamaño coincide con el VAG de referencia facilitado.

Estas pruebas no sustituyen la compilación con el NDK de Android, la prueba del flujo MediaCodec en el teléfono ni la reproducción en PS4.

## Perfil Navigation pendiente

El codificador **VAGp v2.1 / HE-VAG** todavía no está implementado en esta entrega. No se debe usar el codificador KVAG para los efectos de navegación: son formatos distintos.

La referencia HE-VAG utiliza cabecera VAGp de 48 bytes, versión `0x00020001`, 48.000 Hz, dos canales e interleave de `0x10` bytes por canal. El codec HE-VAG usa un predictor distinto de IMA SSI; falta completar y validar su codificación de frames antes de habilitar la salida.

## Integración en Android

El CMake ahora construye dos bibliotecas separadas:

- `themeaudio` (existente, sin cambios de fuentes).
- `themevag` (nuevo).

Instalar el resultado Android ARM64 de `themevag` en `app/src/main/jniLibs/arm64-v8a/libthemevag.so` al compilar el APK. La clase Java nueva detecta si la biblioteca está disponible.

La interfaz de usuario todavía no se conecta en esta etapa. Se hará después de completar ambos perfiles y las validaciones de archivos.
