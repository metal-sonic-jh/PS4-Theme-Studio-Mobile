# PS4 Theme Studio Mobile — Etapa 1.2: PARAM.SFO + GP4

Este parche amplía el motor nativo ARM64 de la Etapa 1. Ahora genera un `sce_sys/param.sfo` binario PSF 1.1 y lo utiliza para validar y generar el manifiesto GP4 de un tema estático.

## Qué cambia

- Añade el generador nativo de PARAM.SFO con 12 campos: `ATTRIBUTE`, `CATEGORY`, `CONTENT_ID`, `CONTENT_VER`, `FORMAT`, `IRO_TAG`, `PROVIDER`, `PUBTOOLINFO`, `PUBTOOLVER`, `TITLE`, `TITLE_ID` y `VERSION`.
- El valor inicial de `PROVIDER` es **PS4 Theme Studio**.
- El cuadro **Identidad del tema** guarda el `Title ID`, el `Content ID` y el nombre del creador en `project.json` y regenera `sce_sys/param.sfo` inmediatamente.
- El editor muestra el estado de PARAM.SFO y ofrece acciones para regenerarlo y generar/actualizar el GP4.
- El generador GP4 valida los metadatos y agrega `theme.xml`, `sce_sys/param.sfo`, `sound/`, `texture/` y los demás archivos del tema.
- `GP4/`, `imports/`, `project.json` y los datos privados del editor se excluyen del manifiesto.
- El motor nativo cambia a ABI 2.

## Integración en el proyecto Android

1. Haz una copia de seguridad de la carpeta actual del proyecto.
2. Descomprime este ZIP y fusiona su carpeta `app/` con la carpeta `app/` de tu proyecto.
3. Acepta reemplazar los archivos que coincidan dentro de este parche.
4. **No reemplaces ni borres** `app/src/main/cpp/CMakeLists.txt`, `audio-engine/`, `themeaudio_jni.cpp`, `kvag_decoder.cpp`, `at9_encoder.cpp`, `at9_snd0.cpp`, `at9_tables.cpp`, `libthemeaudio.so` ni otros recursos del convertidor de audio. Este parche no necesita cambiarlos.
5. Conserva `libthemepkg_test.so` por ahora; `NativePkgTest.java` sigue comprobando el resultado 2026 y ahora exige ABI 2 para el motor nuevo.

Los archivos incluidos son solo los necesarios para esta función: `MainActivity.kt`, `NativePkgEngine.java`, `NativePkgTest.java`, los tres archivos C++ del motor y este README.

## Compilar la biblioteca nativa ARM64

Desde la raíz del proyecto en Code on the Go:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"
export ANDROID_NDK_HOME="$NDK"
export NDK_HOME="$NDK"
export LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}"
mkdir -p app/src/main/jniLibs/arm64-v8a

"$NDK/bin/clang++" \
  --sysroot="$SYS" \
  -B"$SYS/usr/lib/" \
  -L"$SYS/usr/lib/" \
  -std=c++17 -O2 -fPIC -shared \
  -fexceptions -frtti \
  app/src/main/cpp/pkg_engine/pkg_engine_core.cpp \
  app/src/main/cpp/pkg_engine/pkg_engine_jni.cpp \
  -lc++_shared \
  -o app/src/main/jniLibs/arm64-v8a/libthemepkg.so
```

Comprueba que el archivo se haya creado:

```bash
ls -lh app/src/main/jniLibs/arm64-v8a/libthemepkg.so
```

Después compila la APK:

```bash
./gradlew assembleDebug
```

Instala la APK resultante y abre un tema.

## Cómo probar PARAM.SFO y GP4

1. Abre o crea un proyecto de tema estático.
2. En **IDENTIDAD DEL TEMA**, pulsa **Editar ID y nombre del creador**.
3. Modifica `Title ID`, `Content ID` y/o el creador. El campo de creador propone `PS4 Theme Studio` por defecto.
4. Pulsa **Guardar**. La aplicación debe actualizar `sce_sys/param.sfo` inmediatamente.
5. Revisa que la tarjeta PARAM.SFO muestre el archivo generado y su tamaño.
6. Pulsa **Generar / actualizar GP4**. El manifiesto se guarda en:

   `Download/Themes Files/<Nombre del tema>/GP4/<Nombre_del_tema>.gp4`

El archivo binario se genera en:

`Download/Themes Files/<Nombre del tema>/sce_sys/param.sfo`

Puedes cambiar los IDs y el nombre del creador después; al guardar, el SFO se vuelve a escribir usando los nuevos valores.

## Identificadores de prueba

Los proyectos nuevos usan `CUSA00000` como Title ID provisional para facilitar las primeras pruebas. **Cámbialo por el Title ID que corresponda antes de preparar un tema para distribución.** El `Content ID` debe contener exactamente el mismo Title ID y respetar el formato `XXXXXX-CUSA00000_00-ABCDEFGHIJKLMNOP`.

## Alcance y limitaciones

- Esta etapa genera y valida PARAM.SFO y genera el manifiesto GP4.
- **Todavía no genera un PKG instalable.** La construcción del PFS y del contenedor PKG se implementará y probará en una etapa posterior.
- El GP4 no representa una firma retail de Sony ni garantiza por sí mismo que el PKG final se pueda instalar.
- La función está destinada al formato de tema estático del sistema PS4 (`CATEGORY=ac`, `FORMAT=obs`, `IRO_TAG=2`).

## Verificaciones realizadas en el entorno de desarrollo

- Compilación del núcleo C++17 con advertencias tratadas como errores: correcta.
- Compilación del puente JNI en el entorno host y comprobación de sus tres símbolos: correcta.
- Prueba de llamada Java/JNI: ABI 2 y generación de PARAM.SFO y GP4: correcta.
- Lectura independiente del PSF generado: 12 campos detectados y valores comprobados.
- Lectura XML independiente del GP4: correcta; los archivos `project.json` e `imports/` quedaron excluidos.
- La compilación Gradle de la APK **no pudo ejecutarse en este entorno de desarrollo**, porque el Gradle Wrapper necesita descargar Gradle y no hay conexión de red ni Android SDK local aquí. La compilación final de APK se debe confirmar en COTG.
