# Etapa 4.2Q25 — Exportación del candidato PKG desde Android

## Base

Aplicado sobre `PS4_Theme_Studio_Mobile_0.3.2_AUDIO_CONVERTER_ALPHA(2).zip`. Este ZIP ya contiene Q18–Q24, el ensamblador de entradas especiales y el pipeline real de proyecto. No se vuelven a copiar ni reemplazar esos módulos.

## Qué incorpora Q25

- Expone `build_finalize_verify_real_theme_project_pkg()` mediante JNI.
- Sube el ABI nativo de 4 a 5 para impedir que la app intente llamar la función con una biblioteca antigua.
- Escribe el resultado en `GP4/` mediante temporal `.q25.partial`, comprueba tamaño y publica con rename atómico.
- No sobrescribe PKG existentes.
- Añade a la pantalla del proyecto el botón **Generar PKG experimental (debug)**. Este vuelve a generar SFO y GP4, construye el PFS externo y después exporta el candidato.
- Usa el passcode de 32 ceros del perfil GP4 de tema y entitlement key vacía, conforme al generador de debug existente.
- No modifica el conversor de audio ni `libthemeaudio.so`.

## Compilar la biblioteca JNI ARM64

Desde la raíz del proyecto, con AndroidIDE/Termux:

```bash
export NDK="$ANDROID_HOME/cotgx_ultimate_ndk/cotgx-ndk"
export SYS="$NDK/sysroot"
export CXX="$NDK/bin/clang++"
bash tests/build_themepkg_q25_android.sh
```

Esto recompila únicamente `libthemepkg.so`. No recompila ni sustituye `libthemeaudio.so`.

Después compila el APK:

```bash
./gradlew assembleDebug
```

## Primera prueba

1. Instala el APK nuevo.
2. Abre un tema estático que ya tenga `PARAM.SFO`, `ICON0.PNG`, `PIC1.PNG`, `theme.xml`, textura, audio y Content ID válidos.
3. Pulsa **Generar PKG experimental (debug)**.
4. Si el proceso termina, el archivo queda en `GP4/<Tema>_DEBUG_CANDIDATE_<epoch>.pkg`.

El pipeline requiere que el proyecto pase los validadores Q14/Q15/Q17/Q18/Q22 y que el PFS externo se haya generado correctamente. El perfil de metadatos actual sigue basado en la referencia de tema ya auditada.

## Alcance

La salida es un candidato debug/fPKG con estructura, digests y reproducción determinista de cabecera verificados por el motor. Esto **no es una firma retail Sony**, no demuestra autenticidad retail y no garantiza instalación en PS4. La siguiente etapa debe auditar el archivo exportado y compararlo con el perfil de referencia antes de cualquier prueba de instalación.
