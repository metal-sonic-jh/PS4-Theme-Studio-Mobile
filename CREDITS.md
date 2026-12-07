# Créditos y atribuciones — PS4 Theme Studio Mobile 1.02

## Proyecto

- **Autor y mantenedor:** Metal Sonic JH.
- **Proyecto:** PS4 Theme Studio Mobile.
- **Repositorio:** https://github.com/metal-sonic-jh/PS4-Theme-Studio-Mobile

## Componentes de terceros incorporados

| Proyecto | Uso | Licencia / atribución |
|---|---|---|
| [PS5 AT9 Converter](https://github.com/blackbearreloaded/ps5-at9-converter) — BlackBearReloaded | Base del port C++ del codificador ATRAC9 en `audio-engine/` y fuentes Android reflejadas | GPL-3.0-or-later. Conservar `audio-engine/LICENSE-GPL-3.0.txt` y los avisos SPDX. |
| [LibAtrac9](https://github.com/Thealexbarney/LibAtrac9) — Alex Barney | Tablas ATRAC9 y decodificador ATRAC9 integrado | MIT. Ver `LICENSES/LibAtrac9-MIT.txt` y `app/src/main/cpp/atrac9_decoder/LICENSE-LibAtrac9.txt`. |
| [vgmstream](https://github.com/vgmstream/vgmstream) | Referencia técnica para la matriz de coeficientes HE-VAG | Aviso permisivo reproducido en `THIRD_PARTY_NOTICES_VAGP.md`; no se incorpora el proyecto completo. |
| [huntdown-vita](https://github.com/xob0t/huntdown-vita) — xob0t | Referencia técnica para predictor/cuantización VAGp | MIT. Ver `LICENSES/huntdown-vita-MIT.txt`; la implementación C++ incluida es independiente. |

## Referencias técnicas, no dependencias incorporadas

- [LibOrbisPkg](https://github.com/maxton/LibOrbisPkg) y [OpenOrbis](https://github.com/OpenOrbis): documentación y referencia de estructuras de paquetes PS4.
- [pkg-extractor-android](https://github.com/not-so-vishal/pkg-extractor-android): referencia de experiencia de almacenamiento Android; no se afirma que su código esté incorporado.
- Android SDK, NDK, CMake, Gradle y AndroidIDE: herramientas de construcción, no código fuente del producto distribuido por este repositorio.

## Recursos gráficos heredados y marcas

La carpeta `app/src/main/assets/original_creator/` contiene recursos recuperados de PS4 Theme Creator v1.3. Se atribuyen al proyecto/creadores originales; **no se ha podido verificar una licencia que autorice su redistribución**. Este crédito no concede permiso ni convierte esos archivos en recursos libres. Los derechos de los recursos y marcas de PlayStation/PS4 pertenecen a sus titulares. Antes de redistribuir esos recursos fuera del contexto actual, debe obtenerse autorización o sustituirse por recursos originales/licenciados.

## Alcance de las licencias

No se asigna una licencia única a todo el repositorio: conviven código original, componentes con licencias distintas y recursos gráficos de licencia no verificada. No añadas una licencia global GPL/MIT que cubra archivos que no estén autorizados por sus titulares. Conserva los avisos y textos completos de licencia junto con los componentes correspondientes.

## Independencia

PS4 Theme Studio Mobile es un proyecto comunitario independiente y no oficial. No está afiliado, patrocinado ni respaldado por Sony Interactive Entertainment.
