# Estado de compilación — PS4 Theme Studio Mobile 0.3.2-alpha

- Rama base: editor estático 0.2.6 con vista previa XMB conservada.
- Audio: flujo combinado de importación preparada y conversión nativa.
- Música: `Importar AT9` instala `sound/bgm_home.at9`; `VAG → AT9` convierte archivos `.vag`/`.kvag` cuyo encabezado sea `KVAG` (IMA SSI).
- Efectos: tres importadores VAG independientes para `se_cursor.vag`, `se_decide.vag` y `se_cancel.vag`; se copian sin transcodificación.
- Motor nativo: JNI + C++17 + codificador ATRAC9 bajo `app/src/main/cpp/`; debe compilarse como `arm64-v8a/libthemeaudio.so` con COTG C++ Engine.
- Validación host: compilación CMake de la biblioteca JNI con cabeceras JDK y ejecución Java→JNI→KVAG→AT9 completadas; salida detectada como ATRAC9 48 kHz estéreo.
- APK Android: no generada en este entorno. Se debe compilar en COTG después de generar `app/src/main/jniLibs/arm64-v8a/libthemeaudio.so`.
- PS4: reproducción del AT9 generado todavía pendiente de prueba real en consola.
- Compatibilidad no incluida: VAGp/PS-ADPCM y HE-VAG no son entradas del conversor de esta alfa; el importador de efectos acepta KVAG y VAGp.
- No incluye todavía generación de `param.sfo`, GP4 ni PKG.
- Licencias: se incluye GPL-3.0 y avisos de los componentes ATRAC9.
