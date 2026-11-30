# PS4 Theme Studio Mobile 0.3.2 — integración VAGp Stage 4

## Base y aplicación

Esta instantánea se construyó sobre `PS4_Theme_Studio_Mobile_0.3.2_CURRENT(1).zip` y se le aplicó el contenido de `PS4_Theme_Studio_Mobile_0.3.2_VAGP_NAV_STEREO_UI_STAGE4_PATCH.zip`.

Las etapas anteriores de KVAG/MP3 y almacenamiento ya estaban presentes en la base subida; no fue necesario volver a aplicar los parches Stage 1/2 de KVAG. Las etapas antiguas VAGp UI Stage 1 e Integration Stage 2 quedan supersedidas por Stage 4, que contiene la integración acumulada más reciente.

## Qué quedó integrado

- Nuevo encoder nativo VAGp v2.1 / HEVAG estéreo (`vagp_encoder.cpp`) y coeficientes asociados.
- JNI independiente `nativeEncodeVagp`, manteniendo `nativeEncodeKvag` en `libthemevag.so`.
- Convertidor Java MP3 → PCM16 mediante `MediaCodec` → VAGp.
- Selector múltiple de MP3 para sonidos VAGp de navegación y biblioteca independiente.
- Menús y rutas diferenciadas:
  - KVAG de música: `Download/Theme Studio Files/VAG Files/VAG Music Theme/`
  - VAGp de navegación: `Download/Theme Studio Files/VAG Files/VAG Navigation/`
- Validación que impide intercambiar KVAG e VAGp.
- `build_themevag_android.sh` y tarea Gradle `buildThemeVagNative`, ejecutada antes de `preBuild`.
- Se conserva la tarea `buildThemePkgNativeQ27`; ambas tareas nativas quedan como dependencias de `preBuild`.

## Elementos que se preservaron

- `audio-engine/`, `themeaudio_jni.cpp`, los fuentes ATRAC9 y `libthemeaudio.so` no se modificaron con Stage 4.
- El encoder fuente KVAG `kvag_encoder.cpp` no fue reemplazado.
- El target `themeaudio` de CMake permanece separado de `themevag`.
- El motor PKG/Q27 y su tarea Gradle se conservaron.
- El proyecto estable original no se modificó; esta es una copia integrada nueva.

SHA-256 de la biblioteca ATRAC9 conservada en esta instantánea:
`cb5fb8116a99563ddf6162ffc84bd1611340dcafdcfc982ec5e048d46497c0dc`

## Validaciones realizadas en el entorno host

- `bash tests/run_vag_encoder_selftests.sh`: PASS para KVAG, round-trip KVAG y VAGp/HEVAG estéreo.
- Compilación host de los tres fuentes nativos VAG con `-Wall -Wextra -Werror`: PASS.
- Exportación de los símbolos JNI `nativeEncodeKvag` y `nativeEncodeVagp`: PASS.
- `bash -n` de los scripts VAGp y KVAG: PASS.
- Se confirmó que el `libthemevag.so` incluido en la base aún es el binario anterior (SHA-256 `19b99443f060bb7a20871cf32394cc1a134b1cf1e71a5d5ad0fdd9421e395ab8`). La tarea Gradle Stage 4 lo reconstruye desde las fuentes actuales antes de `preBuild`.

## Pendiente antes de considerar VAGp terminado

1. En CoGo, compilar `libthemevag.so` con el NDK ARM64 real. El entorno host de esta integración no tenía el Android NDK/SDK, por lo que no se declara una compilación Android exitosa.
2. Construir e instalar un APK de prueba; abrir las pantallas KVAG y VAGp y probar la conversión real con `MediaCodec`.
3. Probar en una PS4 los VAGp resultantes, usando los roles `se_cursor.vag`, `se_decide.vag` y `se_cancel.vag`.

## Pendientes funcionales detectados en la revisión

- El selector múltiple y el proceso por lotes están implementados para VAGp Navigation; el flujo KVAG Music Theme todavía recibe un MP3 por operación. Si el requisito es selección múltiple también para KVAG, hace falta una etapa adicional.
- La carpeta de proyectos se crea actualmente como `Theme Studio Files/theme files` (minúsculas), aunque la estructura acordada indica `Theme Studio Files/Theme Files`. Hace falta corregir el nombre con migración segura, copiando contenido y sin borrar la carpeta anterior.

No se incluye un APK nuevo. Se excluyeron del ZIP las carpetas temporales `.gradle`, `.kotlin`, `app/build` y `build`; las bibliotecas fuente/empacables bajo `app/src/main/jniLibs` se conservaron.
