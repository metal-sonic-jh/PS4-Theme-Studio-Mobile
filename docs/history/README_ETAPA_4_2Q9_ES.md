# Etapa 4.2Q.9 — Integración de entradas especiales con PKG Candidate Builder

## Requisitos

Aplicar previamente los parches 4.2Q.4, 4.2Q.5, 4.2Q.6, 4.2Q.7 y 4.2Q.8 sobre el proyecto 0.3.2. Este parche es incremental y no vuelve a incluir esos módulos.

## Archivos

- `app/src/main/cpp/pkg_engine/pkg_special_candidate_integration.h`
- `app/src/main/cpp/pkg_engine/pkg_special_candidate_integration.cpp`
- `tests/pkg_special_candidate_integration_selftest.cpp`
- `tests/run_pkg_special_candidate_integration_selftest.sh`

## Función

`prepare_theme_candidate_with_special_entries()` valida que el candidato tenga los seis registros especiales con IDs, tamaños y flags del perfil de referencia. Rechaza metadatos ausentes/duplicados, Content ID o passcode distintos y payloads especiales duplicados. Luego agrega los seis payloads plaintext producidos por el ensamblador 4.2Q.8.

`write_theme_candidate_with_special_entries()` entrega el candidato preparado al `write_theme_pkg_candidate()` existente. Por tanto, `IMAGE_KEY`, `LICENSE_DAT` y `LICENSE_INFO` pasan por el escritor que cifra según los flags y key-index de cada MetaEntry. No hay cifrado manual adicional en el adaptador.

`GENERAL_DIGESTS` permanece reservado para el finalizador de digests. El adaptador no finaliza digests ni cabecera.

## Prueba Android

Desde la raíz del proyecto:

```bash
CXX="$CXX" SYS="$SYS" \
bash tests/run_pkg_special_candidate_integration_selftest.sh
```

La prueba crea un candidato estructural temporal con payloads de prueba, comprueba la preservación del PFS y descifra independientemente las tres entradas cifradas para comprobar que el escritor las transformó una sola vez.

## Alcance

El resultado es un candidato estructural de depuración. Esta etapa no produce un PKG finalizado ni certifica autenticidad retail de Sony o instalación en PS4.
