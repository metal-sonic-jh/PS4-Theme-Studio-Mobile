# Q27 — corrección de identidad PKG

- Eliminado el Content ID fijo de Metal Sonic de la prueba de proyecto real.
- El runner lee el Content ID desde `sce_sys/param.sfo` cuando no se proporciona explícitamente.
- El pipeline exige coincidencia exacta entre el Content ID solicitado y los campos `CONTENT_ID` / `TITLE_ID` del SFO fuente.
- Añadidas pruebas positivas y negativas para identidad PSF.
- Las sugerencias nuevas de Content ID usan sufijo hash determinista de 48 bits para reducir colisiones de nombres largos.
- Validaciones más estrictas en Kotlin y Java.
- ABI nativo 6 y recompilación Q27 previa al empaquetado Gradle.
- Conversor de audio y sus fuentes permanecen intactos.
