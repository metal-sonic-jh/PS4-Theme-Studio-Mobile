# PS4 Theme Studio Mobile 0.3.2 — VAGp estéreo + mejora visual

## Qué agrega

- Convertidor **MP3 → VAGp v2.1 / HEVAG estéreo** para los sonidos de navegación de PS4.
- Selección múltiple de MP3, conversión por lotes y biblioteca con opción de eliminar archivos.
- Decodificación MP3 mediante `MediaCodec`, remuestreo nativo a 48 kHz y codificación HEVAG separada por canal.
- Fuentes mono convertidas a dual-mono; fuentes estéreo conservan sus canales izquierdo/derecho.
- Inicio renovado con tarjetas separadas para música KVAG y navegación VAGp, perfiles técnicos, recuento de archivos y galería de temas.
- Pantallas de audio con jerarquía visual, colores de acento distintos y rutas visibles.
- Validación estricta para que VAG Navigation acepte VAGp/HEVAG v2.1 estéreo y nunca KVAG.
- Reconstrucción de `libthemevag.so` ARM64 a partir de las fuentes en cada `preBuild`.

## Separación obligatoria de audio

| Motor/formato | Función | Carpeta / destino |
|---|---|---|
| **KVAG / IMA SSI** | Música de fondo de los temas | `Theme Studio Files/VAG Files/VAG Music Theme/` |
| **VAGp v2.1 / HEVAG** | Sonidos de navegación: cursor, confirmar y cancelar | `Theme Studio Files/VAG Files/VAG Navigation/` |
| **ATRAC9** | Formato musical final del tema (`bgm_home.at9`) | Se mantiene en `libthemeaudio.so` |

KVAG y VAGp no son variantes intercambiables. `libthemevag.so` conserva entradas JNI independientes para `nativeEncodeKvag` y `nativeEncodeVagp`. ATRAC9 no se modifica.

## Referencia Slime Rancher (corrección importante)

Se analizaron los tres archivos del `sound.zip` del tema Slime Rancher: `se_cursor.vag`, `se_decide.vag` y `se_cancel.vag`. Todos son VAGp v2.1, 48.000 Hz y **estéreo de dos canales**, con interleave de 16 bytes. El byte de canales está en `0x1E`; su valor es `2`. FFmpeg identifica estos ficheros como mono si los abre con su demultiplexor genérico PSX-VAG, por lo que esa lectura no sirve para inferir la disposición estéreo. El parser de vgmstream para versión `0x00020001` confirma la lectura del número de canales en `0x1E`, división del tamaño por canales y el interleave `0x10`.

El patrón común por canal en esas referencias es: un frame inicial vacío, frames de audio HEVAG (los intermedios con flag `0`, el último con flag `1`) y un frame terminal `00 07` con nibbles `0x7`. En `se_cursor.vag` el último frame flag `1` conserva audio; en los otros dos su payload es silencio. El flag `1` se aplica al último bloque codificado y no se crea como bloque vacío adicional.

Los detalles medidos y los tamaños de las tres muestras se documentan en `tests/vag_encoder/SLIMERANCHER_VAGP_REFERENCE_PROFILE_ES.md`. Los audios del tema no se incluyen en el parche.

## Implementación

- `app/src/main/cpp/vag/src/kvag_encoder.cpp` sigue siendo el codificador KVAG existente, sin cambios.
- `app/src/main/cpp/vag/src/vagp_encoder.cpp` crea VAGp estéreo con HEVAG de 128 predictores y cuatro taps, remuestreo a 48 kHz, historiales L/R independientes e interleave `0x10`.
- `app/src/main/cpp/vag/src/themevag_jni.cpp` exporta ambos métodos y reporta VAGp estéreo.
- `app/src/main/cpp/CMakeLists.txt` conserva `themevag` como biblioteca separada de `themeaudio`/ATRAC9.
- `app/build.gradle.kts` añade el build forzado de `libthemevag.so` ARM64 antes de `preBuild`.
- La UI presenta por separado KVAG Music Theme y VAGp Navigation, con selección múltiple y bibliotecas independientes.

## Aplicación segura

1. Mantén intacta la versión estable. Haz una copia ZIP del proyecto local antes de aplicar el parche.
2. Aplícalo sobre una copia correspondiente a `PS4_Theme_Studio_Mobile_0.3.2_CURRENT(1).zip`.
3. No copies bibliotecas `.so` de escritorio. `libthemevag.so` debe compilarse para `arm64-v8a` mediante Gradle/NDK.
4. En CoGo, ejecuta `bash tests/run_vag_encoder_selftests.sh`.
5. Después construye e instala el APK de prueba. Comprueba que `libthemevag.so` carga, convierte los tres MP3 de muestra y que los archivos resultantes se reproducen correctamente como sonidos de navegación en PS4.

## Validación realizada en entorno host

- KVAG encoder self-test: PASS.
- KVAG encode/decode round-trip: PASS (MSE=1.05768e-05).
- VAGp v2.1 HEVAG estéreo, layout/interleave y decodificación independiente por canal: PASS (MSE L=67.642,84; R=66.032,71 en escala PCM16²).
- Compilación de las fuentes JNI/C++ en host con `-Wall -Wextra -Werror`: PASS.
- Exportación de los símbolos JNI `nativeEncodeKvag` y `nativeEncodeVagp`: PASS.
- Análisis binario de los tres VAGp de referencia Slime Rancher: cabecera, canales, interleave, tamaños, frecuencia y marcadores de cierre concordantes.

**Pendiente obligatorio:** no se ejecutó el NDK ARM64 de CoGo en este entorno, tampoco el build APK, prueba de carga JNI en Android, decodificación con `MediaCodec` ni reproducción en una PS4 física. El convertidor es una implementación candidata validada en host; no se declara todavía como compatible en consola.
