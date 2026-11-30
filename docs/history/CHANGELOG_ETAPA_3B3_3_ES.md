# Cambios — Etapa 3B.3.3

- Corregido layout exterior según comparación con `OpenOrbis/LibOrbisPkg`.
- Corregido hash FPT del archivo raíz `/pfs_image.dat`.
- Corregidos `NBlock`, `Ndblock` y `SizeCompressed` del inode PFSC.
- Corregida la reserva única del bloque vacío posterior al FPT.
- Añadido validador independiente de bytes serializados y pruebas negativas de regresión.
- Actualizadas pruebas de layout y ensamblador.
- Marcada documentación de 3B.3.1 y 3B.3.2 como histórica/superada.
- No se modificaron JNI, Gradle, `pkg_engine_core` ni archivos del convertidor de audio.
