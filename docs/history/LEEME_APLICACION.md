# Parche de actualización a código probado + colores editables

Este parche está preparado para aplicarse sobre `PS4_Theme_Studio_Mobile_0.3.2_RECOVERY`.

1. Haz una copia completa de tu carpeta del proyecto antes de aplicar el parche.
2. Descomprime el contenido de este ZIP dentro de la raíz de la copia del proyecto, conservando las rutas y permitiendo reemplazar archivos.
3. El parche actualiza la base al código de `VISUAL_CROP_FULL` + `PHONE_PS4_CROP_PATCH` y añade el editor de colores.
4. No borres la copia anterior ni la APK estable.
5. El proyecto conserva `compileSdk = 34`; si tu SDK local solo tiene Android 36, cambia temporalmente `compileSdk = 36` para compilar y restáuralo después, como en la compilación anterior.
6. Verificación estática: `python tools/verify_theme_colors.py`.

El parche incluye los cambios de VAGp/HEVAG del código probado porque el `MainActivity.kt` de teléfono depende de `Mp3ToVagpConverter` y de los símbolos JNI correspondientes. No se sustituyen los motores ATRAC9/KVAG ni el motor PKG Q27.
