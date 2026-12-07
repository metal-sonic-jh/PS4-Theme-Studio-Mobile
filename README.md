# PS4 Theme Studio Mobile 1.02

**Crea temas estáticos para PlayStation 4 directamente desde Android y genera el archivo PKG en el propio dispositivo.** No requiere un PC para el flujo de creación previsto.
**English documentation:** [README_EN.md](README_EN.md) · [Build instructions (English)](BUILDING_EN.md)


PS4 Theme Studio Mobile reúne un editor de temas, administración de proyectos, recursos gráficos y herramientas de audio, junto con un motor nativo para construir paquetes de tema PS4. El proyecto está orientado a usuarios que trabajan desde teléfonos Android.

## Características

- Creación y edición de proyectos de temas estáticos de PS4.
- Importación y organización de fondos, iconos y recursos del tema.
- Escalado de pixel art mediante vecino más cercano, sin interpolación borrosa.
- Generación de la estructura de tema y del paquete PKG desde Android.
- Herramientas de audio con perfiles separados: KVAG para música y VAGp para sonidos de navegación; conversión ATRAC9 disponible mediante el motor correspondiente.
- Vista previa del tema dentro de la aplicación.
- Interfaz localizada y operación local, sin depender de un servicio web para crear el proyecto.

## Estado y alcance

Versión de proyecto: **1.02** (`versionCode` 18). El alcance actual es la creación de **temas estáticos**. La investigación de temas dinámicos, vídeo, GIF y overlays cinematográficos está pausada y no se anuncia como función disponible.

La versión 1.02 integra el decodificador LibAtrac9 (MIT) para generar vistas previas WAV desde archivos ATRAC9, corrige el manejo de frames variables y mejora los recortadores, el escalado pixel-art y la protección de memoria al importar imágenes. Consulta [RELEASE_1.02_ES.md](RELEASE_1.02_ES.md). Las rutas del SDK, NDK, compilador Clang y sysroot varían según el dispositivo y el sistema anfitrión; consulta [BUILDING_ES.md](BUILDING_ES.md). La existencia de código de generación PKG no equivale por sí sola a certificación oficial de Sony: prueba los paquetes generados en un entorno compatible y conserva copias de seguridad.

## Compilar

Consulta **[BUILDING_ES.md](BUILDING_ES.md)** para herramientas, configuración del SDK/NDK y pasos completos. En resumen, desde la raíz del proyecto, configura las rutas reales de tu instalación, localiza `clang++` y su sysroot dentro del NDK y exporta `CXX` y `SYS` antes de ejecutar:

```bash
export GRADLE_USER_HOME="$HOME/.gradle"
bash gradlew --stop
bash gradlew --no-daemon --project-cache-dir "$HOME/.gradle/project-cache-ps4-theme-studio-1.02" assembleDebug
```

En AndroidIDE, estas rutas privadas evitan que Gradle intente escribir su caché dentro de `/storage/emulated/0/Download`. Si aparece `I/O error` en `.gradle/.../executionHistory.bin`, usa este procedimiento y consulta la sección de solución de problemas de la guía de compilación.

APK debug: `app/build/outputs/apk/debug/app-debug.apk`.

## Código de terceros y atribuciones

El proyecto utiliza o consulta trabajos de terceros, entre ellos **PS5 AT9 Converter**, **LibAtrac9**, **vgmstream**, **huntdown-vita**, **LibOrbisPkg** y **pkg-extractor-android**. Sus funciones, enlaces y licencias se detallan en [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md); las licencias completas aplicables se encuentran en `audio-engine/` y `LICENSES/`. Los assets recuperados del antiguo **PS4 Theme Creator v1.3** están identificados por separado y su permiso de redistribución no ha podido verificarse.

## Créditos de recursos gráficos y marcas de terceros

Algunos recursos visuales incluidos en el proyecto proceden del antiguo **PS4 Theme Creator v1.3** o se basan en elementos visuales asociados a la interfaz de PlayStation 4. Esto incluye fondos que recrean el estilo de los fondos de PS4, iconos que representan funciones y aplicaciones de la consola, y el logotipo del programa original.

Se reconoce y agradece el trabajo de los creadores originales de esos recursos y de **PS4 Theme Creator**. Se mantienen estos elementos por su utilidad como recursos de referencia y personalización dentro de una herramienta comunitaria. **No se presentan como creaciones propias de PS4 Theme Studio Mobile ni se reclama su propiedad.**

La inclusión de estos recursos y este reconocimiento no constituyen una afirmación de que estén bajo una licencia abierta, ni sustituyen el permiso de sus titulares cuando sea necesario. No se ha podido verificar una licencia expresa que autorice su redistribución. Los derechos sobre los recursos originales, nombres, logotipos, iconos y marcas continúan perteneciendo a sus respectivos titulares. Si eres titular de alguno de estos materiales y consideras que su inclusión debe modificarse o retirarse, puedes contactar al mantenedor del repositorio para revisar el caso.

**PS4 Theme Studio Mobile es un proyecto independiente y no oficial.** No está afiliado, patrocinado ni respaldado por Sony Interactive Entertainment. “PlayStation” y “PS4”, así como sus logotipos y marcas, pertenecen a sus respectivos titulares.

## Licencias

No se declara una licencia global para todos los archivos del repositorio porque contiene componentes con licencias distintas y assets de procedencia/licencia no confirmadas. Lee [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) y conserva todos los avisos incluidos antes de redistribuir o modificar el proyecto.

## Estructura principal

- `app/` — aplicación Android, recursos, código Kotlin/Java, JNI y bibliotecas ARM64.
- `audio-engine/` — fuente, avisos y validación del codificador ATRAC9/KVAG.
- `tests/` — pruebas y scripts de compilación nativa.
- `tools/` — verificadores del proyecto.
- `ref/` — fixtures binarios de referencia usados por validaciones del formato.
- `docs/` — documentación técnica e historial de etapas.
