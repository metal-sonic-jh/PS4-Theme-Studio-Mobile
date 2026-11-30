# Etapa 4.2C — PKG Body Writer (PS4 Theme Studio Mobile)

## Objetivo

Añadir un escritor independiente para el **cuerpo** de un PKG de tema PS4. Recibe el plan de metadatos de la Etapa 4.2A y escribe las entradas en sus `DataOffset` absolutos, sin tocar el encabezado, el PFS externo ni la firma.

## Archivos

- `app/src/main/cpp/pkg_engine/pkg_body_writer.h`
- `app/src/main/cpp/pkg_engine/pkg_body_writer.cpp`
- `tests/pkg_body_writer_selftest.cpp`

No reemplaza ni modifica los archivos de las Etapas 4.2A/4.2B. Tampoco modifica el motor de audio.

## Comportamiento

1. Comprueba que el plan sea coherente: rangos dentro del cuerpo, offsets sin solapamientos, tabla `METAS`, tabla `ENTRY_NAMES`, reserva `DIGESTS`, y tamaños/offsets de PFS/paquete.
2. Comprueba **todos** los payloads antes de escribir: IDs conocidos, IDs no duplicados y tamaño exacto igual al declarado en metadata. Una entrada requerida ausente produce error.
3. Genera `METAS` desde `PkgLayoutPlan::meta_table_bytes` y `ENTRY_NAMES` desde `PkgLayoutPlan::name_table_bytes`.
4. Si no se proporciona `DIGESTS`, reserva la tabla con ceros (una entrada SHA-256 de 32 bytes por registro), de modo que una etapa posterior pueda rellenarla. Puede aceptar una tabla de digest existente para reproducir/verificar un PKG.
5. Por defecto limpia el rango completo del cuerpo para que el padding y las zonas libres queden en cero.
6. Escribe cada payload en su `DataOffset` absoluto, no en el orden de la tabla de metadatos.

## Límite deliberado de esta etapa

El módulo escribe los bytes que recibe **tal como deben aparecer en el PKG**. No cifra ni descifra entradas. Cuando `Flags1` marca una entrada como cifrada, el llamador debe proporcionar ya el ciphertext correcto; pasar plaintext no lo convierte automáticamente. En particular, esta etapa no crea `ENTRY_KEYS`, `IMAGE_KEY`, `LICENSE_DAT`, `LICENSE_INFO` ni `param.sfo`: sus bytes deben venir preparados por etapas posteriores.

Tampoco calcula hashes finales, firma RSA, crea el PFS, actualiza el encabezado, calcula el tamaño total del archivo ni produce por sí sola un PKG instalable. El flujo completo se integrará más adelante.

## Prueba en Linux

Desde la raíz del proyecto:

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Werror \
  -Iapp/src/main/cpp/pkg_engine \
  app/src/main/cpp/pkg_engine/pkg_container_writer.cpp \
  app/src/main/cpp/pkg_engine/pkg_body_writer.cpp \
  tests/pkg_body_writer_selftest.cpp \
  -o pkg_body_writer_stage4_2c_test

./pkg_body_writer_stage4_2c_test "/ruta/Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg"
```

También se incluye `tests/run_pkg_body_writer_selftest.sh` para Linux; acepta opcionalmente la ruta al PKG de referencia.

## Compilación de prueba en Android ARM64 (AndroidIDE / Code on the Go)

Con el NDK custom que ya usa este proyecto:

```bash
NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
SYS="$NDK/sysroot"

"$NDK/bin/clang++" \
  --target=aarch64-unknown-linux-android24 \
  --sysroot="$SYS" \
  -B"$SYS/usr/lib/" \
  -L"$SYS/usr/lib/" \
  -std=c++17 -O2 -Wall -Wextra -Werror \
  -fexceptions -frtti \
  -Iapp/src/main/cpp/pkg_engine \
  app/src/main/cpp/pkg_engine/pkg_container_writer.cpp \
  app/src/main/cpp/pkg_engine/pkg_body_writer.cpp \
  tests/pkg_body_writer_selftest.cpp \
  -lc++_shared \
  -o pkg_body_writer_stage4_2c_test
```

Ejemplo de ejecución (ajusta la ruta del PKG si lo guardaste en otro lugar):

```bash
cp pkg_body_writer_stage4_2c_test "$HOME/pkg_body_writer_stage4_2c_test"
chmod 700 "$HOME/pkg_body_writer_stage4_2c_test"

LD_LIBRARY_PATH="$NDK/lib:$SYS/usr/lib:${LD_LIBRARY_PATH:-}" \
  "$HOME/pkg_body_writer_stage4_2c_test" \
  "/storage/emulated/0/Download/Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg"
```

Copiar el ejecutable a `$HOME` evita el error `Permission denied` que puede aparecer al intentar ejecutar binarios directamente desde el almacenamiento compartido de Android.

## Resultado esperado con el PKG de referencia

```text
REFERENCE_BODY_BYTE_MATCH=YES
REFERENCE_PKG_LENGTH=8978432
OK: PKG body writer self-test passed
ENTRIES_WRITTEN=12
BODY_OFFSET=8192 BODY_SIZE=1564672
PFS_OFFSET=1572864
RESULT=PASS
```

La prueba extrae las entradas guardadas del PKG de referencia, las escribe con el escritor nuevo y compara todo el rango del cuerpo byte por byte. También comprueba que los bytes previos al cuerpo y los del PFS no sean modificados, que la tabla `DIGESTS` ausente se inicialice en cero y que se rechacen payloads ausentes, duplicados, desconocidos, de tamaño incorrecto y rangos solapados.

## Integración posterior

Esta entrega **no** añade el escritor a JNI ni a la interfaz de la APK. Se mantiene como módulo C++ independiente, para validar la escritura del cuerpo antes de conectar el pipeline de cifrado, digest, PFS y encabezado. No se ha modificado `CMakeLists.txt` ni el motor de audio.
