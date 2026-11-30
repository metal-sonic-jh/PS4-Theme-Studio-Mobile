# Revisión técnica — siguiente etapa: PFS externo

## Conclusión

La siguiente etapa debe ser un módulo independiente `OuterPfsBuilder`, no un intento de envolver el PFS interno con un cifrado simple. El código de referencia LibOrbisPkg 0.5 muestra que el PFS externo es otro filesystem PFS real, con un único archivo comprimido `pfs_image.dat` que contiene el encabezado PFSC y el PFS interno ya construido.

## Flujo de datos confirmado en LibOrbisPkg 0.5

1. El PFS interno se construye primero con bloque `0x10000`, `Sign=false`, `Encrypt=false`.
2. El PFS externo contiene el archivo `pfs_image.dat` (el constructor PFSC escribe su cabecera y después el PFS interno).
3. El PFS externo usa bloques de `0x10000`, `Sign=true`, `Encrypt=true`, `Seed` de 16 bytes cero y `UnknownIndex=1`.
4. El archivo externo se firma con HMAC-SHA256 derivado de EKPFS y Seed. Primero se firman los bloques de datos; después los bloques indirectos/superestructura que dependen de esas firmas.
5. El cifrado se aplica después de firmar, con AES-XTS sobre sectores de `0x1000` bytes. El generador comienza en el sector 16 y omite el grupo especial identificado por `emptyBlock`.
6. El tamaño final externo es `Ndblock * 0x10000`.

## Derivación de claves observada

En `Crypto.ComputeKeys`:

- `H1 = SHA256(uint32_be(index))`
- `H2 = SHA256(ASCII(ContentID padded with NUL to 48 bytes))`
- `EKPFS = SHA256(H1 || H2 || ASCII(passcode de 32 bytes))`
- Para el cifrado, `Kenc = HMAC-SHA256(EKPFS, uint32_le(1) || Seed)`; sus mitades de 16 bytes son tweak key y data key.
- Para las firmas, `Ksign = HMAC-SHA256(EKPFS, uint32_le(2) || Seed)`.

El passcode del proyecto GP4 actual es 32 caracteres ASCII cero. El Content ID debe validarse antes de derivar claves.

## Implementación nativa recomendada

Crear archivos nuevos, sin modificar audio:

- `outer_pfs_builder.h/.cpp`: composición PFS externo, nodos, inodos, FPT, bloques y firmas.
- `pkg_crypto.h/.cpp`: SHA-256, HMAC-SHA256, AES-128-XTS y derivación EKPFS.
- `pkg_engine_jni.cpp` / `NativePkgEngine.java`: exponer primero una acción de prueba que genere solo `outer.pfs` y un informe de validación.

Para Android ARM64, usar las primitivas criptográficas disponibles en el NDK/Android cuando estén enlazadas de forma soportada o integrar una implementación pequeña y auditada de AES-XTS. No asumir que `libcrypto.so` está disponible en el NDK ni depender de binarios de PC. Mantener vectores de prueba conocidos y comparar cada salida con LibOrbisPkg 0.5.

## Pruebas obligatorias antes de pasar al constructor PKG

- El PFS externo se puede abrir/validar con LibOrbisPkg.
- Extraer `pfs_image.dat`, retirar cabecera PFSC y comparar el PFS interno byte por byte con el archivo de entrada.
- Comparar tamaños, seed, flags de modo, bloques, FPT e inodos.
- Validar HMAC por bloques antes de cifrar y lectura/desencriptado XTS después.
- Probar archivos mayores de 12 bloques para cubrir indirect blocks, y directorios vacíos.
- Probar en host y luego ARM64 Android.

## Lo que NO debe adelantarse

El PFS externo no es todavía el PKG final. El constructor PKG es una etapa posterior: cabecera PKG, entradas SC, metadatos, hashes SHA-256, tabla de nombres, `IMAGE_KEY`, cifrado de entradas, licencia/debug data, `PUBTOOLINFO` calculado con el tamaño final y firma debug de cabecera. No marcar instalación PS4 como validada hasta probar un paquete generado por la APK.

## Entradas de imagen del paquete

`icon0.png` y `pic1.png` no son archivos normales del PFS interno: LibOrbisPkg los convierte en entradas especiales del PKG desde `sce_sys/icon0.png` y `sce_sys/pic1.png`. El constructor PKG debe detectarlas y emitir `ICON0_PNG` y `PIC1_PNG`; no meterlas como archivos ordinarios dentro del PFS. `texture/preview.png`, en cambio, sí pertenece al PFS interno.
