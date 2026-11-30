# PS4 Theme Studio Mobile 1.00 — revisión de fuentes

Versión de la aplicación conservada: `versionName = 1.00`, `versionCode = 16`.

## Cambios incluidos en esta revisión

- Se añadió **Recargar temas** en Inicio, tanto cuando la biblioteca está vacía como cuando contiene proyectos. El control vuelve a escanear `Download/Theme Studio Files/theme files/` y solo muestra carpetas con un `project.json` válido de PS4 Theme Studio Mobile.
- La recarga no convierte carpetas de temas extraídas desde PKG: solo lista proyectos editables que contienen el manifiesto `project.json` válido de Theme Studio.
- Se añadió **Recargar archivos** en las bibliotecas KVAG (música) y VAGp (navegación). Cada una vuelve a escanear su propia carpeta y conserva su validación de formato; los perfiles no se mezclan.
- Se completaron traducciones de cadenas fijas y fragmentos dinámicos —incluidos vista previa, icono, opciones, selección múltiple y unidad de bytes— en los 12 idiomas secundarios; también se añadieron los textos de recarga.
- Se retiró del proyecto un `.nomedia` local que contenía una ruta absoluta del dispositivo y se añadió al `.gitignore`.
- Se eliminó del `gradle.properties` la ruta AAPT2 específica de una instalación AndroidIDE; Gradle debe resolver AAPT2 mediante el complemento de Android, sin depender de la ruta privada de un solo dispositivo.
- Se corrigieron las dependencias de fuentes del script de autotest del pipeline de PKG para que enlace los módulos que usa la implementación actual.
- Se actualizaron las referencias de documentación antigua y se archivaron las notas previas de versiones.

## Validación realizada

- Autotests KVAG: codificación y round-trip de codificación/decodificación aprobados.
- Autotest VAGp: perfil estéreo VAGp 2.1 / HEVAG aprobado.
- Autotests PKG aprobados: integración de cifrado del cuerpo, escritura del cuerpo, ensamblado de candidato y finalización/verificación de digests.
- Verificadores de estructura del proyecto y de colores del tema aprobados.
- El catálogo JSON se comprobó: 12 idiomas secundarios, mismo conjunto de 371 claves y 126 fragmentos por idioma, sin traducciones vacías.

## Pendiente antes de distribuir un APK

Esta revisión no se compiló como APK en el entorno de auditoría porque no hay Android SDK/NDK instalados ni una distribución Gradle local disponible. Es necesario reconstruirla con `BUILDING_ES.md` y probar los tres botones de recarga en el teléfono.

Además, `THIRD_PARTY_NOTICES.md` advierte que la licencia/permiso de redistribución de los recursos visuales recuperados de PS4 Theme Creator v1.3 no se ha verificado. Antes de publicar el repositorio o APK con esos recursos, se debe obtener permiso o sustituirlos por assets propios o con licencia compatible.
