# Etapa 4.2Q13 — Validador del filesystem PFS interno real

Q13 añade un segundo lector independiente para el PFS interno ya reconstruido por Q12. No modifica el conversor de audio, el builder, JNI, Gradle ni los archivos de proyecto.

## Qué comprueba
- Superbloque, alineación, cantidad de inodos y bloques.
- Tabla de inodos DinodeS32, tipos, tamaños, contadores y rangos de bloques.
- Super-root, `flat_path_table`, `uroot`, dirents `.`/`..` y recorrido de directorios.
- Hashes de rutas y correspondencia hash→inode en `flat_path_table`.
- Inventario de archivos dentro del PFS frente a los archivos empaquetables del proyecto.
- Lectura de los datos de cada archivo del PFS y comparación byte a byte con su archivo fuente.
- Recursos estáticos obligatorios `theme.xml`, `sound/bgm_home.at9`, `texture/preview.png` y al menos un PNG bajo `texture/background/`.

## Límite deliberado
Este perfil Q13 valida el PFS interno de tema estático generado con extents contiguos directos, como el PFS real Metal Sonic usado en esta etapa. Si encuentra un inode con bloques indirectos o un `collision_resolver`, lo rechaza explícitamente; no los interpreta como válidos. No modifica ni vuelve a validar AES-XTS/HMAC del PFS externo (eso corresponde a Q12), no firma ni cifra y no genera un PKG instalable.

## Ejecución Android ARM64
Desde la raíz `PS4_Theme_Studio_Mobile_0.3.2_AUDIO_CONVERTER_ALPHA`:

```bash
export NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
export SYS="$NDK/sysroot"
export CXX="$NDK/bin/clang++"
THEME_ROOT="/storage/emulated/0/Download/Themes Files/Metal sonic theme"
THEME_GP4="$THEME_ROOT/GP4"
INNER_PFS="$THEME_GP4/Metal_sonic_theme_inner.pfs" \
THEME_ROOT="$THEME_ROOT" CXX="$CXX" SYS="$SYS" \
bash tests/run_pkg_real_theme_inner_pfs_validation.sh
```

El ejecutable temporal se coloca en `$HOME` para evitar el montaje `noexec` del almacenamiento compartido. Se esperan los contadores del PFS real, no valores codificados.
