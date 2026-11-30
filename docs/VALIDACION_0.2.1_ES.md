# Validación estática 0.2.1

Se comprobaron en el código fuente:

- Existe un único método de escena PS4 (`ps4MenuPreview`) invocado desde el editor.
- Los modos se denominan `Background Preview` y `Function Preview`.
- Los iconos de contenido y funciones se pueden tocar y abren el selector asociado a su clave de recurso.
- Los dos fondos se importan por separado.
- Hay acciones para restablecer iconos y fondos sin borrar otros metadatos del proyecto.
- Se conservan los campos de identidad Title ID, Content ID y Provider.
- Se conserva la ruta `Download/Themes Files`.
- No existe permiso INTERNET en el manifiesto.

Esta validación estática no equivale a compilar `:app:assembleDebug` ni a probar la aplicación en Android. La compilación y el comportamiento táctil deben confirmarse en Code on the Go y en el teléfono.
