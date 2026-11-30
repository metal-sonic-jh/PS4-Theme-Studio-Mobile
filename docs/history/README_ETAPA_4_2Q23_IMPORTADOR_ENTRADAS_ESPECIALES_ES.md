# Etapa 4.2 — Q23: importador de entradas especiales del proyecto

Q23 incorpora un lector estricto para los cinco payloads de sistema que Q18/Q22 todavía recibían desde el llamador como fixtures. No modifica el conversor de audio ni cambia todavía el comportamiento del pipeline Q22.

## Formato de proyecto

Crear esta carpeta dentro del proyecto de tema:

```text
GP4/
└── system_entries/
    ├── entry_keys.bin   (0x800 bytes)
    ├── image_key.bin    (0x100 bytes)
    ├── license.dat      (0x400 bytes)
    ├── license.info     (0x200 bytes)
    └── psreserved.dat   (0x2000 bytes)
```

Los archivos deben contener bytes reales de origen compatibles con el proyecto y el perfil PKG. Q23 no genera claves, licencias ni datos reservados, y no acepta archivos faltantes, enlaces simbólicos, directorios ni tamaños incorrectos. La carga es atómica: ante cualquier error, devuelve cero payloads.

El módulo entrega los bytes como entradas plaintext al pipeline de cifrado existente; las entradas que el metadata marca como cifradas siguen siendo transformadas por `write_theme_pkg_body_with_encryption`. No se debe copiar ciphertext de un PKG y volver a cifrarlo como si fuera plaintext.

## Prueba Android ARM64

Desde la raíz del proyecto:

```bash
CXX="$CXX" SYS="$SYS" NDK="$NDK" \
bash tests/run_pkg_system_entry_payloads_q23_selftest.sh
```

Esperado:

```text
PASS Q23 maps all five system-entry source files to exact PKG IDs
PASS incorrect size is rejected and partial payload output is cleared
PASS missing system entry is rejected
RESULT=PASS
```

## Alcance y límites

- Q23 agrega y prueba el importador independiente; no cambia el pipeline Q22 ni reemplaza aún los fixtures de la compilación real.
- Los tamaños/IDs corresponden al perfil de entradas especiales ya validado por el escritor de contenedor del proyecto.
- La prueba usa archivos sintéticos solo para probar el lector y sus gates; no demuestra que esos bytes sean válidos para instalar en PS4.
- No valida firma RSA de Sony, autenticidad retail, ni descifra/valida semánticamente claves o licencias.
- No instalar el resultado en PS4 basándose únicamente en esta prueba.
