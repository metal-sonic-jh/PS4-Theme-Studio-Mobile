# Informe de validación del motor de audio 0.3.0-alpha

**Entorno:** Linux host, C++17, GCC, FFmpeg/FFprobe. La prueba Android/PS4 queda pendiente.

## KVAG → PCM: igualdad exacta

Se compararon los bytes PCM s16le producidos por el decodificador KVAG nativo con los bytes obtenidos por FFmpeg desde los mismos archivos. `cmp` no encontró diferencias en ninguno de los tres casos.

| Archivo de origen | Tasa | Canales | Duración | PCM comparado |
|---|---:|---:|---:|---:|
| `se_cancel.vag` | 24,000 Hz | 2 | 2.592 s | 248,832 bytes |
| `se_cursor.vag` | 44,100 Hz | 2 | 0.261229 s | 46,080 bytes |
| `se_decide.vag` | 24,000 Hz | 2 | 0.192 s | 18,432 bytes |

SHA-256 de los KVAG originales:

- `se_cancel.vag`: `bbe74c19bc53481228e17d861486fdfc54ac9ece389a2c302190ebeac72fc059`
- `se_cursor.vag`: `5a327808ff6e990f21dacca80008ba134d800b06ac03f0cac2c2aee1c652ade4`
- `se_decide.vag`: `1c86495b5b73eb1a7504232087e6d34b910452bd1d704f07492e77c0c65e7af7`

## PCM → ATRAC9

Con 144 kbps, estéreo 48 kHz y bucle activado, el codificador produjo:

| Resultado | Duración | Tamaño | FFprobe | Decodificación FFmpeg |
|---|---:|---:|---|---|
| `se_cancel.at9` | 2.592 s | 47,016 bytes | ATRAC9, 48 kHz, 2 ch, 144 kbps | PASS |
| `se_cursor.at9` | 0.261229 s | 5,160 bytes | ATRAC9, 48 kHz, 2 ch, 144 kbps | PASS |
| `se_decide.at9` | 0.192 s | 4,008 bytes | ATRAC9, 48 kHz, 2 ch, 144 kbps | PASS |

La llamada JNI también se ejecutó de extremo a extremo en host Java 21: `NativeAudioEngine.nativeConvertKvagFile` generó `se_cancel.at9` y la salida pasó FFprobe y el decodificador FFmpeg. Esto valida el símbolo JNI, la transferencia de rutas y parámetros y el uso del núcleo C++ en host; no sustituye la compilación NDK para Android.

## Comparación del contenedor con la referencia MIMI

Los 52 bytes completos del chunk `fmt ` de cada salida generada coinciden exactamente con los 52 bytes de `bgm_home.at9` de MIMI. Las salidas también contienen `fact`, `smpl` (loop) y `data`, igual que la referencia.

La referencia MIMI `bgm_home.at9` tiene 617,256 bytes, 48 kHz, estéreo y 144 kbps según FFprobe; sin embargo, el decodificador ATRAC9 de FFmpeg reporta errores de bloques al intentar decodificar sus datos. Por eso la referencia se usa para comparar metadatos/estructura, no como prueba de decodificación exitosa. No se concluye que el archivo de referencia esté dañado.

## Límites y estado real

- Los tres `.vag` de MIMI tienen firma `KVAG`; el resultado no demuestra compatibilidad con VAGp/PS-ADPCM o HE-VAG.
- Los tres archivos de entrada son efectos cortos; se usaron como muestras técnicas del decodificador/codificador, **no como música real de fondo**.
- La salida se debe probar primero en Code on the Go/Android y luego instalarse en un tema real de PS4 para confirmar reproducción y bucle.
- El módulo nativo usa el codificador ATRAC9 GPL-3.0-or-later y las tablas LibAtrac9 MIT; se incluyen avisos y licencia.
