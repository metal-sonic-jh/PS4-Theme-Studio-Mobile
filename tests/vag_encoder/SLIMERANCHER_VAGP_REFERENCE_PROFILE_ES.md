# Perfil VAGp de referencia — tema Slime Rancher

Se inspeccionó `sound.zip` entregado con el proyecto. El ZIP contiene `se_cursor.vag`, `se_decide.vag` y `se_cancel.vag`, usados como referencias de navegación. No se copian sus datos de audio dentro del parche.

## Estructura común observada

| Archivo | Tamaño completo | Payload declarado | Frecuencia | Canales (offset 0x1E) | Frames por canal | Duración por canal |
|---|---:|---:|---:|---:|---:|---:|
| `se_cursor.vag` | 2.000 B | 1.952 B | 48.000 Hz | 2 | 61 | 35,58 ms |
| `se_cancel.vag` | 12.432 B | 12.384 B | 48.000 Hz | 2 | 387 | 225,75 ms |
| `se_decide.vag` | 18.192 B | 18.144 B | 48.000 Hz | 2 | 567 | 330,75 ms |

- Firma `VAGp`, versión big-endian `0x00020001`.
- Cabecera de 48 bytes; frecuencia 48.000 Hz.
- El campo de 32 bits en `0x1C` es `0x00000200`; el byte en `0x1E` indica dos canales.
- El payload contiene pares de bloques HEVAG de 16 bytes: canal 0 y canal 1, con interleave `0x10`.
- Cada bloque contiene 28 muestras; los estados de predicción de cada canal son independientes.
- Cada canal comienza con un frame inicial vacío; el último frame de audio lleva flag `1` y puede contener las últimas muestras; a continuación aparece un frame terminal `00 07` seguido por `77`.
- Los frames intermedios de audio usan flag `0`. En `se_cursor.vag`, el último frame flag `1` conserva datos ADPCM no nulos; en `se_cancel.vag` y `se_decide.vag`, su payload es silencio. Por eso el flag `1` marca el último frame codificado y no debe añadirse como bloque vacío aparte.

## Consecuencias para el convertidor

1. La salida debe ser estéreo de 48 kHz. Cuando el MP3 fuente sea mono, se duplica a dual-mono; si es estéreo, se conserva L/R.
2. Re-muestrear a 48 kHz antes de codificar.
3. Codificar cada canal HEVAG por separado y mantener su propio historial de cuatro muestras.
4. Marcar el último frame codificado con flag `1` sin borrar su payload; añadir después un único frame terminal flag `7`.
5. Intercalar cada frame izquierdo/derecho en bloques contiguos de 16 bytes.
6. Declarar en la cabecera el tamaño total del payload de ambos canales y el marcador de dos canales observado.
7. Mantener separados VAGp/HEVAG de navegación, KVAG/IMA SSI de música y ATRAC9.

La identificación de canales/interleave sigue el parser de VAGp v2.1 de vgmstream (`src/meta/vag.c`), y la interpretación de HEVAG sigue su decodificador `src/coding/psv_decoder.c`. El tema original se usa solo como referencia técnica: el parche no incluye ni redistribuye esos tres archivos de audio.
