# Integración ATRAC9 — versión 1.02

Se integra LibAtrac9 C (MIT) dentro de `libthemeaudio.so`. La vista previa AT9 se decodifica a WAV PCM temporal mediante JNI y luego se reproduce con Android MediaPlayer; Android solo reproduce PCM/WAV, no decodifica ATRAC9. La fuente original no se modifica.

La implementación actual genera una vista previa de hasta 12 segundos y reconoce contenedores RIFF/WAVE con chunk `fmt ` extensible y GUID ATRAC9. Se valida en tiempo de ejecución el perfil/configuración del códec mediante LibAtrac9.

La pantalla Ajustes incorpora guía de uso, descripción del proyecto, creador Metal Sonic JH, créditos y referencias de licencia.

Pendiente para validación de dispositivo: compilar ARM64 en AndroidIDE y probar archivos AT9 reales del codificador integrado y extraídos de temas PS4. No declarar compatibilidad universal hasta completar esas pruebas.
