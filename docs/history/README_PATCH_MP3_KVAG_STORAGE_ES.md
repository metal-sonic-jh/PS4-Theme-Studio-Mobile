# PS4 Theme Studio Mobile 0.3.2 — MP3 → KVAG + organización de almacenamiento

## Alcance

Este parche conecta en la interfaz el motor independiente MP3 → KVAG/IMA SSI y reorganiza las carpetas de salida solicitadas. Se basa en `PS4_Theme_Studio_Mobile_0.3.2_AUDIO_CONVERTER_ALPHA(4).zip` y combina las fuentes Stage 1 con las correcciones Stage 2.

No modifica los fuentes ni los binarios de `themeaudio`/ATRAC9 o `themepkg`/PKG. No incluye ni reemplaza archivos `.so` precompilados. Tampoco implementa HE-VAG/VAGp.

## Archivos y carpetas de almacenamiento

La aplicación crea y utiliza:

```text
Download/
└── Theme Studio Files/
    ├── theme files/                 # proyectos de temas estáticos
    ├── GP4 Theme Files/
    │   └── <Nombre del tema>/       # GP4, PFS interno y PFS externo
    ├── PKG Themes/
    │   └── <Nombre del tema>/       # candidatos PKG de ese tema
    ├── vag files/
    │   ├── vag navegation/          # copias archivadas de VAG de navegación importados
    │   └── vag music theme/          # KVAG musicales creados desde MP3
    └── .app-settings/               # imagen de fondo de la aplicación
```

### Migración segura

En el primer inicio con acceso al almacenamiento, la app copia los proyectos válidos desde `Download/Themes Files/` a `Download/Theme Studio Files/theme files/`. También copia `.app-settings/` y actualiza la preferencia de la imagen de fondo si corresponde.

La carpeta antigua `Download/Themes Files/` no se mueve ni se elimina. Los proyectos con el mismo nombre que ya existan en la nueva ubicación no se sobrescriben. Si una copia falla, se elimina únicamente la copia incompleta nueva y se vuelve a intentar en el siguiente inicio.

### Destinos

- Los proyectos permanecen en `theme files/<tema>/`.
- Los archivos GP4 y los PFS intermedios se generan en `GP4 Theme Files/<tema>/`.
- Los candidatos PKG se generan en `PKG Themes/<tema>/`.
- Los VAG de efectos de navegación importados se archivan como copia en `vag files/vag navegation/`; la instalación original en `sound/` del proyecto sigue funcionando igual.
- Los KVAG musicales creados desde MP3 se guardan en `vag files/vag music theme/`.

## Flujo MP3 → KVAG

1. Abre un proyecto y entra en `AUDIO DEL TEMA`.
2. Pulsa `MP3 → VAG (KVAG)` y selecciona un archivo `.mp3`.
3. Android `MediaExtractor`/`MediaCodec` decodifica a PCM16 temporal.
4. `libthemevag.so` codifica KVAG/IMA SSI a 44.100 Hz estéreo.
5. El archivo `.vag` se publica en `vag files/vag music theme/` con nombre único.
6. Para instalarlo como música del tema, pulsa el botón existente `VAG → AT9`, selecciona ese archivo y continúa con el flujo ATRAC9 ya existente.

La conversión MP3 → KVAG no instala ni reemplaza automáticamente `sound/bgm_home.at9`. El usuario conserva el control del paso posterior KVAG → AT9.

**Importante:** el `.vag` musical generado es un contenedor KVAG/IMA SSI. No es VAGp/HE-VAG. La carpeta `vag navegation/` organiza VAG de navegación importados; este parche no añade todavía un codificador HE-VAG.

## Aplicación

1. Conserva una copia de seguridad del proyecto.
2. Extrae este ZIP sobre la raíz del proyecto `PS4_Theme_Studio_Mobile_0.3.2_AUDIO_CONVERTER_ALPHA` o sobre tu copia de trabajo en `$HOME/projects/PS4_Theme_Studio_Mobile_0.3.2`.
3. Conserva las rutas incluidas y acepta reemplazar `MainActivity.kt`, `CMakeLists.txt` y las fuentes Java/C++ VAG del parche.
4. No reemplaces `libthemeaudio.so`, `libthemepkg.so`, `libc++_shared.so` ni otros binarios existentes.
5. Compila `themevag` con el NDK Android ARM64 y copia el resultado a `app/src/main/jniLibs/arm64-v8a/libthemevag.so`.
6. Compila la APK debug y prueba primero con una copia de un MP3.

### Compilación de `themevag` en Code on the Go

```bash
P="$HOME/projects/PS4_Theme_Studio_Mobile_0.3.2"
NDK="$HOME/android-sdk/ndk/29.0.14206865"
CMAKE="$HOME/android-sdk/cmake/3.22.1/bin/cmake"
NINJA="$HOME/android-sdk/cmake/3.22.1/bin/ninja"
"$CMAKE" -S "$P/app/src/main/cpp" -B "$HOME/tmp/themevag-build" -G Ninja -DCMAKE_MAKE_PROGRAM="$NINJA" -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-30 -DANDROID_STL=c++_shared -DCMAKE_BUILD_TYPE=Release
"$CMAKE" --build "$HOME/tmp/themevag-build" --target themevag -j2
cp "$HOME/tmp/themevag-build/libthemevag.so" "$P/app/src/main/jniLibs/arm64-v8a/libthemevag.so"
```

Después:

```bash
cd "$HOME/projects/PS4_Theme_Studio_Mobile_0.3.2" && ./gradlew assembleDebug
```

APK esperada:

`app/build/outputs/apk/debug/app-debug.apk`

## Pruebas

La prueba nativa del codificador y el round-trip KVAG → decodificador existente pasaron en el entorno de preparación:

- `KVAG encoder self-test: PASS`
- `KVAG encode/decode roundtrip: PASS`

La compilación Gradle completa y la prueba real de MediaCodec deben ejecutarse en CoGo/Android, donde están disponibles el SDK, NDK y la distribución Gradle del usuario. La reproducción final en PS4 debe verificarse después.
