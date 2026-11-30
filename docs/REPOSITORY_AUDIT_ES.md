# Auditoría técnica — PKG Extractor Android

Repositorio examinado: https://github.com/not-so-vishal/pkg-extractor-android

## Comportamiento de almacenamiento observado

- `AndroidManifest.xml` declara `android.permission.MANAGE_EXTERNAL_STORAGE`.
- `MainActivity.hasAllFiles()` comprueba `Environment.isExternalStorageManager()` en Android 11+.
- `askAllFiles()` abre `Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION` para que el usuario habilite el permiso especial.
- `outBase()` devuelve `Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_DOWNLOADS)/pkgextracted` en modo Downloads.
- En `extract()`, el programa crea la ruta con `mkdirs()` y comprueba `canWrite()`.
- `Engine.kt` usa la ruta de destino recibida.
- `extractor_adapter.cpp` añade `pkg.GetTitleID()` a la carpeta base y extrae los archivos allí. Esto explica la carpeta final `Download/pkgextracted/HAZE00001` que aparece en la captura del usuario.
- `MainActivity` usa `ACTION_OPEN_DOCUMENT_TREE` únicamente para la opción de carpeta personalizada.

## Consecuencia para Theme Studio

Podemos replicar el patrón de acceso a Descargas y sustituir la carpeta base por `Download/Themes Files`. Para nuevos temas, el nombre proporcionado por el usuario será el nombre de la carpeta. Para importar temas empaquetados, una fase posterior podrá usar el título/Title ID extraído del PKG.

## Diferencias deliberadas en la prueba 0.1.0

- La prueba no incorpora el motor C++ del extractor; no necesita NDK para probar creación/listado de carpetas.
- Se implementa un proyecto Android Kotlin mínimo y sin dependencias externas.
- Se genera `theme.xml` estático inicial y `project.json` para reabrir el estado.
- Se reserva `sce_sys/`, `sound/` y `texture/` con subcarpetas del catálogo estático de Theme Studio 0.9.0.
- `GP4/` y `param.sfo` real se dejan para la fase de compilación, para no crear archivos falsos.
- La importación de imágenes usa el selector del sistema y copia la selección a `imports/` dentro del proyecto.

## Licencia

El repositorio de referencia declara GPL-2.0-or-later y señala que su motor de extracción procede de shadPS4/shadPS4Plus. Este prototipo no copia código fuente del extractor: implementa de nuevo el comportamiento de almacenamiento en Kotlin. Una futura reutilización de su motor C++ deberá auditar y cumplir las licencias de todos los componentes incorporados.
