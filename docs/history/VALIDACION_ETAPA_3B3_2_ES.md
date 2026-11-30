> **AVISO: DOCUMENTO HISTÓRICO SUPERADO.** La Etapa 3B.3.3 corrigió el layout después de compararlo con LibOrbisPkg. Los resultados de 114 bloques / 7,471,104 bytes de este informe son incorrectos para el PFSC de referencia. Usa la documentación de Etapa 3B.3.3: 113 bloques / 7,405,568 bytes.

---

# Informe de validación — Etapa 3B.3.2

## Base
Proyecto recibido: `PS4_Theme_Studio_Mobile_0.3.2_AUDIO_CONVERTER_ALPHA.zip`.

Se conservaron las implementaciones recibidas de 3A, 3B.1, 3B.2 y 3B.3.1. Se añadieron únicamente el ensamblador de imagen y su autotest.

## Validación realizada
Compilación host con:
- GCC: `-std=c++17 -O2 -Wall -Wextra -Werror`
- Clang: `-std=c++17 -O2 -Wall -Wextra -Werror`

Ambas compilaciones y ejecuciones terminaron correctamente.

## Casos comprobados
- Imagen pequeña con payload sintético y copia exacta.
- Superbóloque en bloque 0.
- Serialización de tabla de inodos.
- Super-root y dirents.
- Tabla FPT.
- Bloque reservado cero.
- Directorio uroot.
- Padding cero del último bloque.
- Archivo de 13 bloques que requiere una referencia indirecta.
- Caso de tamaño PFSC Metal Sonic: 6,946,816 bytes.
- Imagen externa Metal Sonic: 114 bloques / 7,471,104 bytes.
- Rechazo de tamaño de payload incompatible con el plan.

## Límites explícitos
Esta subetapa todavía NO:
- firma bloques HMAC-SHA-256;
- cifra sectores AES-XTS;
- genera un archivo directamente desde rutas del teléfono (el API actual recibe bytes en memoria);
- demuestra que LibOrbisPkg acepte la imagen intermedia;
- genera un PKG ni cambia el motor principal.

Las firmas quedan en cero y la cabecera mantiene los flags de formato planificados para el PFS externo final. La imagen es un artefacto intermedio de desarrollo y no debe instalarse en PS4.

## Cálculo de referencia
- PFS interno: 6,881,280 bytes.
- Cabecera PFSC: 65,536 bytes.
- PFSC completo: 6,946,816 bytes.
- Bloques de PFSC: 106.
- Bloques totales externos: 114.
- Tamaño de imagen externa: 7,471,104 bytes.
