# Validación de Etapa 3B.3.4

## Resultado local
Compilación y ejecución correctas con GCC y Clang usando C++17, `-Wall -Wextra -Werror`.

Salida de ambas ejecuciones:

```text
OK: filesystem PFS image writing, exact file size, byte-for-byte readback, empty-path rejection, invalid-layout rejection and preservation of existing output
PFSC_BYTES=131072 OUTER_BYTES=524288 READBACK_BYTES=524288
```

## Casos cubiertos
1. Genera una imagen esperada en memoria.
2. Escribe la imagen a un archivo binario.
3. Comprueba el número de bytes devueltos.
4. Reabre el archivo y compara tamaño y todos los bytes.
5. Rechaza ruta vacía.
6. Rechaza dimensiones de layout incorrectas.
7. Verifica que un input inválido no trunca/modifica el archivo previo.

## Interpretación
La prueba demuestra escritura/lectura binaria exacta en el host para el caso sintético. Falta ejecutar la misma prueba ARM64 en el teléfono. No prueba compatibilidad con un lector PS4 ni con LibOrbisPkg, y el resultado permanece sin HMAC/AES-XTS.
