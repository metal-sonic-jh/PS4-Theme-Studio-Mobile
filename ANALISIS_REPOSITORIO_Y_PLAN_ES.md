# PS4 Theme Studio Mobile — Auditoría y primera implementación

## 1. Qué aprendimos del extractor Android

El repositorio de referencia crea `Download/pkgextracted/` y utiliza acceso especial a todos los archivos para escribir directamente en almacenamiento compartido. El nombre final del directorio de extracción procede del Title ID leído del PKG. La captura facilitada muestra el resultado `Download/pkgextracted/HAZE00001` con `sce_sys/`, `sound/`, `texture/` y `theme.xml` en la raíz.

Archivos relevantes del repositorio:

- `app/src/main/AndroidManifest.xml`: declara `MANAGE_EXTERNAL_STORAGE`.
- `app/src/main/java/com/example/pkgextractor/MainActivity.kt`: comprueba el permiso, abre Ajustes y establece `Download/pkgextracted` como destino.
- `app/src/main/java/com/example/pkgextractor/Engine.kt`: ejecuta la extracción hacia la ruta de destino recibida.
- `app/src/main/cpp/extractor_adapter.cpp`: añade `pkg.GetTitleID()` a la ruta base.

La prueba de Theme Studio utiliza el mismo patrón de almacenamiento, pero implementado en Kotlin por separado.

## 2. Estructura del proyecto de tema

```text
Download/
└── Themes Files/
    └── Metal Sonic Theme/
        ├── project.json
        ├── theme.xml
        ├── sce_sys/
        ├── sound/
        ├── texture/
        │   ├── background/
        │   ├── function_icon/
        │   └── content_icon/
        └── imports/    (se crea al importar una imagen)
```

`GP4/` aparecerá únicamente en el futuro proceso de compilación. `sce_sys/param.sfo` se generará cuando estén definidos los metadatos de paquete, usando el escritor PSF que se porte desde `app/pkg_project.py`; no se debe crear un archivo vacío.

## 3. Relación con Theme Studio 0.9.0

La edición 0.9.0 ya define 23 espacios de imagen y la estructura de salida estática. El nuevo proyecto móvil prepara las carpetas que corresponden a esos espacios. La siguiente fase de edición visual debe portar las dimensiones y rutas del catálogo sin cambiar el formato raíz que utiliza un tema PS4 extraído.

## 4. Fases

- **0.1.0 Storage Test:** crear, listar, reabrir, importar y verificar carpetas/archivos en Descargas.
- **0.2.x Editor estático:** portar los campos de metadatos y 23 espacios de imagen del editor 0.9.0.
- **0.3.x Recursos:** redimensionado, transparencia, theme.xml y audio compatible, todo local.
- **0.4.x GP4:** crear `GP4/` y producir un GP4 real.
- **0.5.x PKG Android:** portar/adaptar el empaquetador con soporte `pkg_ps4_theme` y validar la cabecera, PFS, metadatos y contenido.

El PKG no se considerará listo hasta validarlo fuera de la app y probarlo en PS4 real.
