# Corrección R2 — enlace del runtime C++ Android

Fecha: 26-11-2026

## Diagnóstico confirmado

La biblioteca compilada `libthemeaudio.so` declaraba simultáneamente `libc++.so` y `libc++_shared.so` en `DT_NEEDED`. El `link.txt` generado por COTG mostraba `-L. -lc++`, mientras que ambos `CMakeLists.txt` del proyecto no añadían esa opción. El origen observado es la configuración de enlace global que llega al proyecto desde el entorno de compilación COTG.

## Cambios incluidos

Se actualizan ambos archivos para aplicar la misma corrección:

- `app/src/main/cpp/CMakeLists.txt` (el que compila COTG).
- `audio-engine/CMakeLists.txt` (fuente mantenida del motor).

Después de `project()`, se eliminan `-lc++` y `-L.` únicamente de `CMAKE_EXE_LINKER_FLAGS` y `CMAKE_SHARED_LINKER_FLAGS`, y se actualizan sus valores de caché. No se modifica el código JNI, el decodificador KVAG, el encoder ATRAC9 ni la interfaz.

Se conserva el parche de diagnóstico Java/Kotlin y la configuración de empaquetado JNI `useLegacyPackaging = true` de la versión anterior.

## Aplicación

Extraer este ZIP sobre el proyecto existente, conservando la carpeta raíz. Antes de compilar, eliminar solamente la caché de compilación nativa generada:

```sh
rm -rf app/build/cotg_native_build/arm64-v8a
```

Después reconstruir el plugin C++ Engine desde COTG y exportar de nuevo `libthemeaudio.so` y `libc++_shared.so` a `app/src/main/jniLibs/arm64-v8a/`. No reutilizar el `.so` anterior.

## Validación obligatoria

Antes de instalar la APK, ejecutar:

```sh
readelf -d app/src/main/jniLibs/arm64-v8a/libthemeaudio.so | grep NEEDED
```

El resultado no debe contener `libc++.so`. Debe contener `libc++_shared.so` (además de las dependencias Android habituales, como `liblog.so`, `libdl.so`, `libm.so` y `libc.so`). Si `libc++.so` sigue apareciendo, no instalar todavía: revisar el nuevo `link.txt` y `CMakeCache.txt`, porque COTG podría volver a inyectar la opción después de procesar el proyecto.

Esta corrección modifica la configuración del proyecto, pero todavía requiere una compilación real en COTG y una prueba de carga en el dispositivo. No se afirma que el motor ya esté validado en Android.
