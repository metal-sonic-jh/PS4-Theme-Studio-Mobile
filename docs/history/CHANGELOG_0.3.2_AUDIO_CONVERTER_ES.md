# PS4 Theme Studio Mobile 0.3.2-alpha — Conversor ATRAC9 restaurado

## Cambios

- Se restaura la acción **VAG → AT9** para generar la música de inicio ATRAC9 desde la propia aplicación.
- Se conserva **Importar AT9** para usuarios que ya tienen la música convertida.
- Se conservan los tres selectores independientes de efectos VAG y sus nombres PS4:
  - Cursor → `sound/se_cursor.vag`.
  - Confirmar → `sound/se_decide.vag`.
  - Cancelar → `sound/se_cancel.vag`.
- Se recuperan las opciones de bitrate (72, 96, 120, 144, 168 y 192 kbps) y bucle.
- El conversor valida la firma `KVAG` antes de llamar a JNI y valida el RIFF/WAVE ATRAC9 antes de instalarlo.
- Reemplazo protegido mediante archivo temporal y respaldo de `bgm_home.at9`.
- El motor nativo se compila mediante COTG C++ Engine desde `app/src/main/cpp/CMakeLists.txt`; la salida esperada es `app/src/main/jniLibs/arm64-v8a/libthemeaudio.so`.
- Si el `.so` todavía no está instalado, solo se deshabilita en la práctica la conversión; la importación de AT9 y VAG preparados continúa disponible.
- Se conserva el editor gráfico y la disposición XMB de 0.2.6/0.3.1.

## Compatibilidad del conversor

Esta etapa convierte únicamente KVAG/IMA SSI con firma `KVAG`. No convierte VAGp/PS-ADPCM ni HE-VAG. Los VAGp no deben enviarse al conversor; los efectos VAG existentes se copian directamente y se validan por firma.

## Estado de validación

- Se realizan verificaciones estáticas del flujo de importación y conversión.
- Se compilan las fuentes del conversor en host como prueba del motor, JNI y lógica C++ cuando el entorno lo permite.
- **No se declara compilada la biblioteca Android `libthemeaudio.so` ni generada la APK en este entorno.** Deben completarse con el complemento COTG C++ Engine en el teléfono.
- La reproducción final del `bgm_home.at9` generado debe comprobarse en una PS4 real.
