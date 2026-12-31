# Plan de Implementación y Migración: `libharu` -> `bpdf` (Blood puro)

Este documento define el orden paso a paso para portar `upstream/libharu` a Blood puro en `bpdf`, garantizando **cero dependencias externas** (`deps: []`), **máximo rendimiento** (`std.bytes.Bytes`, slices `[u8]`, tipos `Copy`, cero copias innecesarias) y **transparencia**.

- **Reglas del proyecto:** [`AGENTS.md`](AGENTS.md)
- **Inventario estricto línea por línea:** [`PORT_PROGRESS.md`](PORT_PROGRESS.md)
- **Monitor automático (sin IA):** `python3 scripts/port_status.py`

> **Convención de conteo:** cada parte lista **todos** los archivos de `upstream/libharu` que le corresponden (`.c` y `.h`) y su cifra `L` es la suma exacta de esos archivos. Los headers están asignados a su fase en `PORT_PROGRESS.md` para que el monitor por fase coincida con este plan.
> **Comprobación global:** 40.981 L de núcleo + headers + 100.077 L de tablas CJK = **141.058 L**.

## Fase 1 — Cimientos y Núcleo (`F1-Núcleo`) — 7.476 L

### Parte 1: Higiene, Errores, Tipos y Utilidades — 2.981 L
- Revisar `src/hpdf_mmgr.c` (248 L), `src/hpdf_list.c` (335 L), `include/hpdf_mmgr.h` (85 L) e `include/hpdf_list.h` (88 L) para confirmar que se sustituyen por *ownership* y `Vec<T>` de Blood; marcarlos `[-]` en `PORT_PROGRESS.md`.
- `src/hpdf_error.c` (118 L) + `include/hpdf_error.h` (219 L) -> `src/error.blood` (`enum Error` idiomático con `fails { Error }`).
- `include/hpdf_types.h` (635 L) -> `src/types.blood` (`Point`, `Rect`, `RgbColor`, `CmykColor`, `PageSize`, `PageDirection`, `LineCap`, `LineJoin`, etc.).
- `include/hpdf_consts.h` (549 L) + `include/hpdf_conf.h` (86 L) -> `src/consts.blood`.
- `src/hpdf_utils.c` (453 L) + `include/hpdf_utils.h` (165 L) -> `src/utils.blood` (conversión rápida de enteros/flotantes a texto PDF directo en `std.bytes.Bytes`).

### Parte 2: Streams y Compresión — 1.746 L
- `src/hpdf_streams.c` (1.466 L) + `include/hpdf_streams.h` (280 L) -> `src/streams.blood` sobre `std.bytes.Bytes` y `std.compress.deflate`.

### Parte 3: Modelo de Objetos PDF y `xref` — 2.749 L
- `src/hpdf_objects.c` (181 L), `src/hpdf_null.c` (34 L), `src/hpdf_boolean.c` (50 L), `src/hpdf_number.c` (52 L), `src/hpdf_real.c` (64 L), `src/hpdf_name.c` (74 L), `src/hpdf_string.c` (214 L), `src/hpdf_binary.c` (120 L), `src/hpdf_direct.c` (74 L), `src/hpdf_array.c` (366 L), `src/hpdf_dict.c` (520 L) + `include/hpdf_objects.h` (644 L) -> `src/objects.blood`.
- `src/hpdf_xref.c` (356 L) -> `src/xref.blood` (numeración de objetos indirectos, tabla `xref` y `trailer`).
- **Hito 1:** generar y validar el primer archivo PDF mínimo válido (página en blanco) con `blood test`. El PDF se construye a nivel de objetos/xref usando diccionarios genéricos; **no** requiere `catalog.blood`, `pages.blood` ni `doc.blood` (esos módulos pertenecen a F2). Debe empezar por `%PDF-`, contener tabla `xref`, `trailer` y terminar en `%%EOF`.

## Fase 2 — Documento, Páginas y Dibujo (`F2-Documento`) — 10.886 L

### Parte 4: Catálogo, Metadatos, Páginas, Operadores y API pública — 10.886 L (8.633 L C + 2.253 L headers)
1. `src/hpdf_catalog.c` (385 L) + `include/hpdf_catalog.h` (93 L) -> `src/catalog.blood`.
2. `src/hpdf_info.c` (172 L) + `include/hpdf_info.h` (51 L) -> `src/info.blood` (metadatos `/Info`: título, autor, fechas).
3. `src/hpdf_gstate.c` (122 L) + `include/hpdf_gstate.h` (83 L) -> `src/gstate.blood` (estado gráfico `q`/`Q`, matrices, fuentes).
4. `src/hpdf_ext_gstate.c` (153 L) + `include/hpdf_ext_gstate.h` (41 L) -> `src/ext_gstate.blood` (transparencia/alpha/blend).
5. `src/hpdf_pages.c` (2.402 L) + `include/hpdf_pages.h` (136 L) -> `src/pages.blood` (árbol `/Pages`, `MediaBox`, rotación).
6. `src/hpdf_page_operator.c` (2.930 L) -> `src/page_ops.blood` (líneas, rectángulos, curvas Bézier, arcos, colores, texto, `q`/`Q`).
7. `src/hpdf_doc.c` (2.469 L) + `include/hpdf_doc.h` (165 L) -> `src/doc.blood` (API pública `Document` y `Page`).
8. `include/hpdf.h` (1.674 L) + `include/hpdf_version.h` (10 L) -> `lib.blood` (API pública principal; las fases posteriores amplían sus re-exportaciones).
- **Hito 2:** crear PDFs multipágina con gráficos vectoriales y metadatos.

## Fase 3 — Fuentes y Texto (`F3-Fuentes`) — 13.888 L

### Parte 5A: Fuentes Base14, Type1 y Codificación — 9.554 L (8.715 L C + 839 L headers)
- `src/hpdf_fontdef.c` (59 L) + `include/hpdf_fontdef.h` (406 L) -> `src/fontdef.blood`.
- `src/hpdf_fontdef_base14.c` (4.508 L) -> `src/fontdef_base14.blood` (tablas generadas por script).
- `src/hpdf_fontdef_type1.c` (521 L) -> `src/fontdef_type1.blood` (fuentes Type1 personalizadas `.afm`/`.pfb`).
- `src/hpdf_encoder.c` (3.002 L) + `include/hpdf_encoder.h` (318 L) -> `src/encoder.blood` (WinAnsi, MacRoman, ISO8859-1~16, MSCP1250~8, KOI8-R, etc.).
- `src/hpdf_font.c` (231 L) + `include/hpdf_font.h` (115 L) -> `src/font.blood`.
- `src/hpdf_font_type1.c` (394 L) -> `src/font_type1.blood`.
- **Hito 3:** escribir texto con fuentes estándar (Helvetica, Times, Courier, etc.).

### Parte 5B: Fuentes TrueType, CID y Unicode — 4.334 L
- `src/hpdf_fontdef_tt.c` (2.362 L) -> `src/fontdef_tt.blood` (parser e incrustación TTF).
- `src/hpdf_font_tt.c` (408 L) -> `src/font_tt.blood`.
- `src/hpdf_fontdef_cid.c` (197 L) -> `src/fontdef_cid.blood`.
- `src/hpdf_font_cid.c` (1.090 L) -> `src/font_cid.blood`.
- `src/hpdf_encoder_utf.c` (277 L) -> `src/encoder_utf.blood` (UTF-8).

## Fase 4 — Imágenes (`F4-Imágenes`) — 2.493 L

### Parte 6: Inserción de Imágenes — 2.493 L (2.394 L C + 99 L headers)
- `src/hpdf_image.c` (664 L) + `include/hpdf_image.h` (99 L) -> `src/image.blood` (JPEG / raw RGB).
- `src/hpdf_image_png.c` (724 L) + `src/hpdf_doc_png.c` (210 L) -> `src/image_png.blood` (PNG).
- `src/hpdf_image_ccitt.c` (796 L) -> `src/image_ccitt.blood` (CCITT).

## Fase 5 — Extras de libharu y extensión propia

### Parte 7: Extras opcionales de libharu (`F5-ExtrasPDF`) — 6.238 L (5.458 L C + 780 L headers)
- `src/hpdf_destination.c` (344 L) + `include/hpdf_destination.h` (44 L) -> `src/destination.blood`.
- `src/hpdf_outline.c` (330 L) + `include/hpdf_outline.h` (77 L) -> `src/outline.blood`.
- `src/hpdf_annotation.c` (1.225 L) + `include/hpdf_annotation.h` (102 L) -> `src/annotation.blood`.
- `src/hpdf_page_label.c` (77 L) + `include/hpdf_page_label.h` (38 L) -> `src/page_label.blood`.
- `src/hpdf_namedict.c` (402 L) + `include/hpdf_namedict.h` (80 L) -> `src/namedict.blood`.
- `src/hpdf_shading.c` (233 L) -> `src/shading.blood`.
- `src/hpdf_exdata.c` (69 L) + `include/hpdf_exdata.h` (41 L) -> `src/exdata.blood`.
- `src/hpdf_encrypt.c` (635 L) + `src/hpdf_encryptdict.c` (239 L) + `include/hpdf_encrypt.h` (157 L) + `include/hpdf_encryptdict.h` (69 L) -> `src/encrypt.blood` (**solo RC4/ARC4 + MD5 de 128 bits**, que es lo que implementa libharu).
- `src/hpdf_pdfa.c` (510 L) + `include/hpdf_pdfa.h` (54 L) -> `src/pdfa.blood`.
- `src/hpdf_u3d.c` (1.159 L) + `src/hpdf_3dmeasure.c` (235 L) + `include/hpdf_u3d.h` (61 L) + `include/hpdf_3dmeasure.h` (57 L) -> `src/u3d.blood`.

### Parte 8: Extensión propia fuera de libharu (no cuenta en las 141.058 L)
- **Lector, modificación y actualización de PDFs existentes (`F7-Lector`):** parser propio sobre `std.bytes` (confirmar la API disponible con `blood guide std` antes de diseñar) para abrir un PDF existente (`xref`, objetos, árbol `/Pages`, streams), modificarlo o agregarle páginas/contenido y re-serializar o escribir actualización incremental. **libharu no incluye lector/parser de PDF** (solo generación), así que es alcance nuevo sin líneas upstream; se registra aparte en `PORT_PROGRESS.md` y no se contabiliza en las 141.058 L.
- **AES (extensión opcional):** libharu solo implementa RC4; si se requiere AES, es trabajo nuevo adicional fuera de upstream.

### Fase 6 — Tablas CJK (`F6-CJK`) — 100.077 L
- `src/hpdf_fontdef_cns.c` (474 L), `src/hpdf_fontdef_cnt.c` (326 L), `src/hpdf_fontdef_jp.c` (1.907 L), `src/hpdf_fontdef_kr.c` (1.575 L), `src/hpdf_encoder_cns.c` (36.366 L), `src/hpdf_encoder_cnt.c` (15.312 L), `src/hpdf_encoder_jp.c` (16.132 L), `src/hpdf_encoder_kr.c` (27.985 L).
- Solo al final o bajo demanda mediante script generador.

## Totales de verificación

| Fase | C | Headers | Total |
|---|---:|---:|---:|
| F1-Núcleo | 4.725 | 2.751 | 7.476 |
| F2-Documento | 8.633 | 2.253 | 10.886 |
| F3-Fuentes | 13.049 | 839 | 13.888 |
| F4-Imágenes | 2.394 | 99 | 2.493 |
| F5-ExtrasPDF | 5.458 | 780 | 6.238 |
| **Subtotal core + headers** | **34.259** | **6.722** | **40.981** |
| F6-CJK | 100.077 | 0 | 100.077 |
| **TOTAL** | **134.336** | **6.722** | **141.058** |

Estos totales deben coincidir exactamente con los que muestra `python3 scripts/port_status.py`.

## Flujo obligatorio al completar cada parte
1. Actualizar estados en [`PORT_PROGRESS.md`](PORT_PROGRESS.md).
2. Ejecutar `python3 scripts/port_status.py --strict`.
3. Ejecutar `blood check && blood lint && blood test`.
