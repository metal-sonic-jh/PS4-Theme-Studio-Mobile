# Validación — Etapa 3B.4.1

## Resultado local

El nuevo plan criptográfico se compiló con GCC y Clang usando C++17, `-Wall -Wextra -Werror`.

Pruebas cubiertas:

- EKPFS conocido para Content ID de prueba y passcode de prueba.
- Clave HMAC de firma PFS (índice 2).
- Separación tweak/data de la clave AES-XTS (índice 1).
- AES-XTS-128 de 4 KiB contra un vector de referencia independiente generado con Python `cryptography` 46.0.0; se comparan SHA-256 del sector cifrado y sus primeros 32 bytes, y luego se comprueba descifrado exacto.
- Firma de los bloques de datos antes de la metadata final.
- Orden LIFO: indirecto → FPT → super-root → inodos → cabecera.
- Offset `0x380` y longitud `0x5A0` de la firma de cabecera.
- Inicio XTS en sector 16 y omisión del bloque 4 (sectores 64–79).
- Layout pequeño, layout con 2 entradas indirectas y tamaño Metal Sonic.

## Cifras esperadas

| Perfil | Firmas de datos | Firmas finales | Sectores XTS |
|---|---:|---:|---:|
| PFSC de 2 bloques | 3 | 4 | 96 |
| PFSC de 14 bloques | 15 | 5 | 304 |
| Metal Sonic, 106 bloques PFSC | 107 | 5 | 1776 |

Para el caso Metal Sonic:

- PFS externo: 113 bloques = 7,405,568 bytes.
- PFSC: 6,946,816 bytes.
- XTS: 1776 sectores de 4096 bytes cada uno.
- El bloque 0 permanece sin cifrar y el bloque 4 queda excluido.

## Salida de prueba host

```text
OK: PFS crypto execution plan, LibOrbisPkg signature dependency order, HMAC slot offsets, XTS sector 16 start, empty-block exclusion, EKPFS/subkey known answers and independent AES-XTS-128 reference vector
SMALL_SIGS=7 SMALL_XTS_SECTORS=96 INDIRECT_SIGS=20 INDIRECT_XTS_SECTORS=304 METAL_DATA_SIGS=107 METAL_FINAL_SIGS=5 METAL_XTS_SECTORS=1776 METAL_OUTER_BLOCKS=113
```

La prueba ARM64 en Android queda pendiente de ejecución por el usuario. Este resultado no debe confundirse con un PFS firmado/cifrado ni con validación en hardware PS4.
