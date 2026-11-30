# Corrección 3B.5.3-R1 — Error de compilación Kotlin

## Causa
En `MainActivity.kt`, la vista del PFS externo construía `outerPfsFile` usando `gp4Dir`, una variable que no existe en ese ámbito. Esto producía el error `Unresolved reference 'gp4Dir'` y los errores en cascada para `isFile`, `length` y `name`.

## Corrección
Se usa una ruta basada directamente en el proyecto:

```kotlin
val outerPfsFile = File(project, "GP4/${safePfsName}_outer.pfs")
```

No cambia el formato PFS, el GP4, el audio ni las bibliotecas nativas. Es una corrección de una referencia de ruta en la interfaz Kotlin.

## Aplicación
Extrae este ZIP sobre la raíz del proyecto existente, conservando las carpetas. Reemplaza `app/src/main/java/com/ps4theme/studio/MainActivity.kt`.

## Compilación
Desde la raíz del proyecto:

```bash
bash gradlew assembleDebug
```

No es necesario recompilar `libthemepkg.so` ni `libthemeaudio.so` para esta corrección.

APK esperada:
`app/build/outputs/apk/debug/app-debug.apk`

Esta corrección atiende los cuatro errores Kotlin reportados. La compilación completa debe confirmarse en el entorno Android del usuario.
