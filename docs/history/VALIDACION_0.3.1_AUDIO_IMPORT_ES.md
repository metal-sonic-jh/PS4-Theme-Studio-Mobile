# Validación — 0.3.1-alpha Audio Import

## Resultado de las comprobaciones

- `tools/verify_0_3_1_audio_import.py`: **14/14 comprobaciones estáticas superadas**.
- `tools/verify_layout.py`: **11/11 comprobaciones de diseño XMB superadas**.
- La versión mantiene el orden de funciones Store → Notificaciones → Amigos → Mensajes → Party → Perfil → Trofeos → Ajustes → Alimentación.
- `MainActivity.kt` ya no invoca `NativeAudioEngine`, no presenta el diálogo de biblioteca ausente y no inicia conversiones.
- Se comprueba la estructura RIFF/WAVE extensible y los bloques `fmt `/`data` del AT9; para VAG se reconocen las cabeceras `KVAG` y `VAGp`.
- Los cuatro destinos se fijan dentro de `sound/` y se conserva el archivo de origen: la aplicación instala una copia con el nombre estándar del tema.

## Pendiente de prueba en dispositivo

- No se compiló un APK en este entorno porque no hay Android SDK instalado aquí.
- Falta abrir el proyecto en Code on the Go 26.48, compilarlo e instalarlo en Android 16.
- Falta importar los cuatro archivos reales y comprobar que aparecen con los nombres correctos.
- Falta generar un PKG de tema y probar música y efectos en la PS4. Las validaciones de cabecera no sustituyen esta prueba real.

## Mapeo de importación

| Recurso solicitado | Destino dentro del proyecto |
|---|---|
| Música `.at9` | `sound/bgm_home.at9` |
| Efecto de cursor `.vag` | `sound/se_cursor.vag` |
| Efecto de confirmar `.vag` | `sound/se_decide.vag` |
| Efecto de cancelar `.vag` | `sound/se_cancel.vag` |
