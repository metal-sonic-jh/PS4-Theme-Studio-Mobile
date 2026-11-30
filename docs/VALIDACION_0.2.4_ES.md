# Validación 0.2.4

## Verificaciones implementadas

1. Se procesa la imagen en memoria a las dimensiones de destino.
2. Se codifica como PNG en un archivo temporal.
3. Android vuelve a leer las dimensiones reales del archivo temporal sin decodificar todos sus píxeles.
4. El archivo se mueve a su ruta final dentro de `texture/`.
5. Android vuelve a comprobar las dimensiones del archivo final.
6. Se aplica la misma comprobación a la variante 660 × 660 de iconos de contenido.
7. El manifiesto marca el recurso como verificado en disco.

## Perfil MIMI-TYPH usado

- `homescreen.png`: 1920 × 1080.
- `functionscreen.png`: 1920 × 1080.
- Iconos estándar: 512 × 512.
- Variantes `_4k`: 660 × 660.

Los iconos de función de 128 × 128 siguen siendo provisionales, porque el tema MIMI de referencia no contiene `texture/function_icon`.

## Limitaciones

Esta entrega no afirma una compilación APK ni una prueba en Android real. La comprobación en disco forma parte del código de la app y debe confirmarse en Code on the Go con imágenes de prueba de distintas proporciones.
