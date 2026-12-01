# PS4 Theme Studio Mobile 0.3.2-alpha — Conversor ATRAC9 restaurado

Editor Android offline para proyectos de temas estáticos de PS4. Esta versión conserva la importación de AT9/VAG preparados y vuelve a ofrecer conversión nativa de música KVAG/IMA SSI a ATRAC9.

## Abrir el proyecto
1. Extrae el ZIP en una carpeta nueva.
2. Abre en Code on the Go la carpeta que contiene `settings.gradle.kts`.
3. Antes de compilar la APK por primera vez, genera la biblioteca nativa con el complemento **COTG C++ Engine** siguiendo `audio-engine/BUILD_COTG_ES.md`.
4. Ejecuta `:app:assembleDebug` para empaquetar la biblioteca `libthemeaudio.so` dentro de la APK.

## Audio del tema
La pantalla **AUDIO DEL TEMA** ofrece cuatro recursos con nombres finales fijos:

- Música de inicio: **Importar AT9** ya preparado como `sound/bgm_home.at9`, o **Convertir VAG → AT9** desde un archivo `.vag`/`.kvag` con contenedor KVAG/IMA SSI a `sound/bgm_home.at9`.
- Cursor: importar un `.vag` como `sound/se_cursor.vag`.
- Confirmar: importar un `.vag` como `sound/se_decide.vag`.
- Cancelar: importar un `.vag` como `sound/se_cancel.vag`.

Los nombres de archivo originales pueden ser distintos. La app crea copias dentro del proyecto; no renombra ni modifica los originales. Cada recurso puede reemplazarse o quitarse individualmente. Al instalar la música, importa o convierte, se activa `<homebgm-enable>True</homebgm-enable>` en `theme.xml`; al quitarla se desactiva.

### Alcance del conversor nativo
La ruta actual es:

`KVAG (.vag/.kvag, IMA SSI) → PCM flotante → ATRAC9 → RIFF/WAVE (.at9)`

El decodificador exige firma `KVAG`, cabecera de 14 bytes y admite audio mono/estéreo. **No convierte VAGp/PS-ADPCM ni HE-VAG** en esta versión. Los VAGp pueden continuar importándose como efectos si son compatibles con el formato del tema, pero no son entradas válidas para este conversor.

Bitrates disponibles: 72, 96, 120 y 144 kbps (máximo para reproducción de música de temas en PS4). La opción inicial es 144 kbps y bucle activado. El motor remuestrea a 48 kHz estéreo, conserva el nivel de origen y aplica limitador de pico a -2 dBTP. La entrada está limitada a 64 MiB. El conversor valida el resultado ATRAC9 antes de reemplazar `bgm_home.at9` y usa un temporal/respaldo para proteger el archivo previo.

## Compilar el motor con COTG C++ Engine
La configuración de CMake que debe abrir el complemento es:

`app/src/main/cpp/CMakeLists.txt`

Selecciona `arm64-v8a` y compila el target `themeaudio`. El resultado requerido es:

`app/src/main/jniLibs/arm64-v8a/libthemeaudio.so`

El código Java JNI (`NativeAudioEngine.java`) carga `themeaudio` mediante `System.loadLibrary`. Si COTG ofrece exportar `libc++_shared.so` y el enlace del `.so` lo requiere, coloca también esa biblioteca dentro de la misma carpeta ABI. Comprueba que el nombre sea exactamente `libthemeaudio.so`; no debe quedar dentro de una carpeta adicional.

Después de compilar el motor, reconstruye la APK. La importación de AT9 preparado y de efectos VAG sigue funcionando incluso cuando no está disponible el conversor; solo la acción **VAG → AT9** requiere el `.so`.

## Previsualización estilo Modded Warfare
- `Background Preview` muestra el área de contenido y la fila de funciones superior.
- `Function Preview` muestra una sola fila horizontal, distribuida de forma uniforme, con el icono seleccionado ampliado y su nombre debajo.
- Orden visual: PlayStation Store, Notificaciones, Amigos, Mensajes, Party, Perfil, Trofeos, Ajustes y Alimentación.
- Se conserva el editor de fondos e iconos y el orden XMB validado en 0.2.6.

## Conservado de 0.1.1 / 0.2.x
- Proyectos en `Download/Themes Files/<Nombre del tema>/`.
- Apertura de proyectos existentes y conservación de imágenes importadas.
- Personalización visual de la aplicación y fondo propio de la app.
- Identidad editable: `TITLE_ID`, `CONTENT_ID` y `PROVIDER`.
- Operación offline; no se declara permiso INTERNET.

## Límites
Todavía no se crea `param.sfo`, GP4 ni PKG. La compilación del `.so` mediante COTG C++ Engine y la APK debe completarse en el teléfono. La validación host del conversor no sustituye una prueba real de reproducción de la música en PS4. El codificador ATRAC9 incluye componentes bajo GPL-3.0-or-later; conserva `audio-engine/LICENSE-GPL-3.0.txt` y `audio-engine/NOTICES-upstream.md` al distribuir el proyecto.
