# Control de Portado: `libharu` -> `bpdf` (Blood puro, cero dependencias)

Este archivo lleva el **control estricto línea por línea** del portado directo de `upstream/libharu` hacia Blood puro en `bpdf` (`deps: []`), buscando máximo rendimiento, fluidez y transparencia sin dependencias externas redundantes.

Para recalcular el progreso real en cualquier momento:

```bash
python3 scripts/port_status.py
```

## Convención de estados

- `[ ]` **Pendiente** — aún no portado.
- `[~]` **En progreso** — portado parcialmente.
- `[x]` **Portado** — implementado y probado en Blood.
- `[-]` **Cubierto por `std`/`pdf`** — reemplazado nativamente por `std` de Blood (`Vec`, `std.bytes`, `std.compress.deflate`) o por el paquete oficial `pdf` (sin necesidad de portar 1-a-1 desde C).

> Los headers (`.h`) están asignados a la fase donde se integran (`F1`–`F5`) para que los totales del monitor coincidan con `PLAN.md`. `PORT_PROGRESS.md` solo inventaría `src/*.c` + `include/*.h` de `upstream/libharu` (91 archivos, 141.058 L).

---

## Inventario completo de `upstream/libharu` (59 `.c` + 32 `.h` = 141,058 líneas)

| Estado | Fase | Archivo | Tipo | Lineas | Destino Blood | Notas |
|---|---|---|---|---:|---|---|
| [x] | F1-Núcleo | `src/hpdf_error.c` | core | 118 | `src/error.blood` | 109 códigos verificados contra upstream; `Error.from_code`, `ErrorState` y tests |
| [-] | F1-Núcleo | `src/hpdf_mmgr.c` | core | 248 | `N/A (ownership)` | Gestión de memoria (revisar si se marca `[-]`) |
| [-] | F1-Núcleo | `src/hpdf_list.c` | core | 335 | `N/A (std.Vec)` | Listas dinámicas (sustituible por `Vec<T>`) |
| [x] | F1-Núcleo | `src/hpdf_utils.c` | core | 453 | `src/utils.blood` | 16 funciones portadas (incluye `mem_cpy/str_cpy/mem_cmp/str_cmp/mem_set/str_len/str_str`); `str_str` usa `std.bytes.find` |
| [x] | F1-Núcleo | `src/hpdf_streams.c` | core | 1466 | `src/streams.blood` | `MemStream` sobre `Bytes`; Flate + passthrough DCT/CCITT; archivo modelado con `std.sys.Fs`; callbacks/cifrado diferidos a F2/F5 |
| [x] | F1-Núcleo | `src/hpdf_objects.c` | core | 181 | `src/objects.blood` | Tipos de objeto PDF base |
| [x] | F1-Núcleo | `src/hpdf_null.c` | core | 34 | `src/objects.blood` | Objeto `null` |
| [x] | F1-Núcleo | `src/hpdf_boolean.c` | core | 50 | `src/objects.blood` | Objeto `boolean` |
| [x] | F1-Núcleo | `src/hpdf_number.c` | core | 52 | `src/objects.blood` | Objeto `number` (entero) |
| [x] | F1-Núcleo | `src/hpdf_real.c` | core | 64 | `src/objects.blood` | Objeto `real` (flotante) |
| [x] | F1-Núcleo | `src/hpdf_name.c` | core | 74 | `src/objects.blood` | Objeto `name` (`/Nombre`) |
| [x] | F1-Núcleo | `src/hpdf_string.c` | core | 214 | `src/objects.blood` | Literal/hex con escape; rama encoder/Unicode diferida a F3 y cifrado a F5 |
| [x] | F1-Núcleo | `src/hpdf_binary.c` | core | 120 | `src/objects.blood` | Objeto `binary` |
| [x] | F1-Núcleo | `src/hpdf_direct.c` | core | 74 | `src/objects.blood` | Objetos directos |
| [x] | F1-Núcleo | `src/hpdf_array.c` | core | 366 | `src/objects.blood` | `add/insert/from_box/clear/get_view/len`; referencias indirectas con `ObjRef` en vez de `Proxy` |
| [x] | F1-Núcleo | `src/hpdf_dict.c` | core | 520 | `src/objects.blood` | `add/get_view/remove/find_index/find_key_by_ref` y streams con `/Filter` array; hooks de escritura adaptados a métodos explícitos en F2; `DecodeParms` diferido a F4 |
| [x] | F1-Núcleo | `src/hpdf_xref.c` | core | 356 | `src/xref.blood` | Tabla `xref`, `startxref`, trailer `/Size`, `/Prev`, `reserve`/`set_obj` para slots indirectos; cifrado diferido a F5 |
| [x] | F2-Documento | `src/hpdf_catalog.c` | core | 385 | `src/catalog.blood` | `/Catalog`, `/Pages`, `PageLayout`, `PageMode`, `ViewerPreferences`, `OpenAction` ref, `PageLabels` `Nums`, `Names`/`Outlines` refs y tests; constructores F5 diferidos |
| [x] | F2-Documento | `src/hpdf_info.c` | core | 172 | `src/info.blood` | Metadatos `/Info` (`Author`/`Creator`/`Producer`/`Title`/`Subject`/`Keywords`/`Trapped`/`GTS_PDFXVersion`), formateo/validación `Date` PDF y tests; encoding por `Encoder` diferido a F3 |
| [x] | F2-Documento | `src/hpdf_pages.c` | core | 2402 | `src/pages.blood` | `PagesTree`/`PagesNode`/`Page`, `/Kids`/`/Count`/`/Parent`, cajas, herencia, rotación, zoom, `PageSize`/`PageDirection`, `create_xobject_as_white_rect` y tests; `TextWidth`/`MeasureText` diferidos a F3, imágenes a F4, anotaciones/destinos/3D a F5 |
| [x] | F2-Documento | `src/hpdf_page_operator.c` | core | 2930 | `src/page_ops.blood` | Operadores gráficos (`w`/`J`/`j`/`M`/`d`/`i`/`ri`/`gs`/`sh`, `q`/`Q`/`cm`, `m`/`l`/`c`/`v`/`y`/`h`/`re`, pintado/clip, `circle`/`ellipse`/`arc`, color, texto bajo nivel `BT`/`ET`/`Tf`..`TJ`/`"`), `set_slide_show`, multi-stream y tests; métricas/encoding `ShowText`/`TextOut`/`TextRect` diferidos a F3 |
| [x] | F2-Documento | `src/hpdf_gstate.c` | core | 122 | `src/gstate.blood` | `GState` y `GStateStack`, valores por defecto, `save`/`restore`, límite `LIMIT_MAX_GSTATE` y tests; `font_ref: Option<ObjRef>` hasta F3 |
| [x] | F2-Documento | `src/hpdf_ext_gstate.c` | core | 153 | `src/ext_gstate.blood` | `/ExtGState` (`CA`, `ca`, `BM`), validación de rangos, bloqueo solo-lectura tras `gs` y tests |
| [x] | F2-Documento | `src/hpdf_doc.c` | core | 2469 | `src/doc.blood` | `Document`: ciclo de vida (`new_doc`/`free_doc`/`free_doc_all`/`close` con semántica `HasDoc` de libharu), versión PDF auto-bump, compresión, `/Pages`, `add_page`/`insert_page`/`remove_page`, `Catalog`/`Info`/`ExtGState`, `save_to_stream`/`get_contents`/`read_from_stream`/`save_to_file`, XObject blanco registrado en xref y tests; fuentes F3, imágenes F4 y extras F5 diferidos |
| [ ] | F3-Fuentes | `src/hpdf_fontdef.c` | core | 59 | `src/fontdef.blood` | Definición base de fuentes |
| [ ] | F3-Fuentes | `src/hpdf_fontdef_base14.c` | core | 4508 | `src/fontdef_base14.blood` | Métricas estándar Base14 (Helvetica, Times, Courier...) |
| [ ] | F3-Fuentes | `src/hpdf_fontdef_type1.c` | core | 521 | `src/fontdef_type1.blood` | Fuentes Type1 (`.afm`/`.pfb`) |
| [ ] | F3-Fuentes | `src/hpdf_fontdef_tt.c` | core | 2362 | `src/fontdef_tt.blood` | Parser e incrustación TrueType (TTF) |
| [ ] | F3-Fuentes | `src/hpdf_fontdef_cid.c` | core | 197 | `src/fontdef_cid.blood` | Definición base CID |
| [ ] | F3-Fuentes | `src/hpdf_font.c` | core | 231 | `src/font.blood` | Instancia de fuente en documento |
| [ ] | F3-Fuentes | `src/hpdf_font_type1.c` | core | 394 | `src/font_type1.blood` | Render/uso de fuentes Type1 |
| [ ] | F3-Fuentes | `src/hpdf_font_tt.c` | core | 408 | `src/font_tt.blood` | Render/uso de fuentes TrueType |
| [ ] | F3-Fuentes | `src/hpdf_font_cid.c` | core | 1090 | `src/font_cid.blood` | Fuentes CID / Unicode |
| [ ] | F3-Fuentes | `src/hpdf_encoder.c` | core | 3002 | `src/encoder.blood` | Codificaciones estándar (WinAnsi, MacRoman, UTF) |
| [ ] | F3-Fuentes | `src/hpdf_encoder_utf.c` | core | 277 | `src/encoder_utf.blood` | Soporte UTF-8 |
| [ ] | F4-Imágenes | `src/hpdf_image.c` | core | 664 | `src/image.blood` | Imágenes raw/RGB/JPEG en PDF |
| [ ] | F4-Imágenes | `src/hpdf_image_png.c` | core | 724 | `src/image_png.blood` | Imágenes PNG (integrable con `image` de Blood) |
| [ ] | F4-Imágenes | `src/hpdf_doc_png.c` | core | 210 | `src/image_png.blood` | Helpers de carga PNG en documento |
| [ ] | F4-Imágenes | `src/hpdf_image_ccitt.c` | core | 796 | `src/image_ccitt.blood` | Compresión CCITT fax |
| [ ] | F5-ExtrasPDF | `src/hpdf_destination.c` | core | 344 | `src/destination.blood` | Destinos internos de enlaces |
| [ ] | F5-ExtrasPDF | `src/hpdf_outline.c` | core | 330 | `src/outline.blood` | Marcadores / índice lateral |
| [ ] | F5-ExtrasPDF | `src/hpdf_annotation.c` | core | 1225 | `src/annotation.blood` | Anotaciones, links y widgets |
| [ ] | F5-ExtrasPDF | `src/hpdf_page_label.c` | core | 77 | `src/page_label.blood` | Etiquetas de numeración de página |
| [ ] | F5-ExtrasPDF | `src/hpdf_namedict.c` | core | 402 | `src/namedict.blood` | Diccionarios de nombres |
| [ ] | F5-ExtrasPDF | `src/hpdf_shading.c` | core | 233 | `src/shading.blood` | Degradados / shadings |
| [ ] | F5-ExtrasPDF | `src/hpdf_exdata.c` | core | 69 | `src/exdata.blood` | Datos extendidos |
| [ ] | F5-ExtrasPDF | `src/hpdf_pdfa.c` | core | 510 | `src/pdfa.blood` | Conformidad PDF/A |
| [ ] | F5-ExtrasPDF | `src/hpdf_encrypt.c` | core | 635 | `src/encrypt.blood` | Cifrado RC4/AES |
| [ ] | F5-ExtrasPDF | `src/hpdf_encryptdict.c` | core | 239 | `src/encrypt.blood` | Diccionario `/Encrypt` |
| [ ] | F5-ExtrasPDF | `src/hpdf_3dmeasure.c` | core | 235 | `src/u3d.blood` | Medidas 3D |
| [ ] | F5-ExtrasPDF | `src/hpdf_u3d.c` | core | 1159 | `src/u3d.blood` | Anotaciones U3D |
| [ ] | F6-CJK | `src/hpdf_fontdef_cns.c` | cjk | 474 | `src/cjk/fontdef_cns.blood` | Chino simplificado |
| [ ] | F6-CJK | `src/hpdf_fontdef_cnt.c` | cjk | 326 | `src/cjk/fontdef_cnt.blood` | Chino tradicional |
| [ ] | F6-CJK | `src/hpdf_fontdef_jp.c` | cjk | 1907 | `src/cjk/fontdef_jp.blood` | Japonés |
| [ ] | F6-CJK | `src/hpdf_fontdef_kr.c` | cjk | 1575 | `src/cjk/fontdef_kr.blood` | Coreano |
| [ ] | F6-CJK | `src/hpdf_encoder_cns.c` | cjk | 36366 | `src/cjk/encoder_cns.blood` | Tabla CMap CNS |
| [ ] | F6-CJK | `src/hpdf_encoder_cnt.c` | cjk | 15312 | `src/cjk/encoder_cnt.blood` | Tabla CMap CNT |
| [ ] | F6-CJK | `src/hpdf_encoder_jp.c` | cjk | 16132 | `src/cjk/encoder_jp.blood` | Tabla CMap JP |
| [ ] | F6-CJK | `src/hpdf_encoder_kr.c` | cjk | 27985 | `src/cjk/encoder_kr.blood` | Tabla CMap KR |
| [x] | F2-Documento | `include/hpdf.h` | header | 1674 | `lib.blood` | API pública F2 completa de documento, catálogo, info, páginas (operadores, getters, color spaces, content streams y XObject blanco), ext_gstate y versión + tests; superficie F3–F6 omitida hasta existir sus módulos sin stubs falsos |
| [x] | F1-Núcleo | `include/hpdf_types.h` | header | 635 | `src/types.blood` | 34 enums y structs geométricos/colores (incluye `AnnotFlgs`, `AnnotIntent`, `LineAnnotEndingStyle`, `LineAnnotCapPosition`, `StampAnnotName`) |
| [x] | F1-Núcleo | `include/hpdf_consts.h` | header | 549 | `src/consts.blood` | Constantes de formato/límites/permisos/flags + 238 códigos `COUNTRY_*` y 135 `LANG_*` |
| [x] | F1-Núcleo | `include/hpdf_objects.h` | header | 644 | `src/objects.blood` | Modelo `PdfObj/PdfArray/PdfDict/ObjRef`; `Proxy` y hooks de escritura reemplazados por ownership/`ObjRef` explícito |
| [ ] | F3-Fuentes | `include/hpdf_fontdef.h` | header | 406 | `src/fontdef.blood` | Estructuras de fuentes |
| [ ] | F3-Fuentes | `include/hpdf_encoder.h` | header | 318 | `src/encoder.blood` | Estructuras de codificación |
| [x] | F1-Núcleo | `include/hpdf_streams.h` | header | 280 | `src/streams.blood` | `MemStream`, filtros y kinds; FileReader/Writer/Callback modelados con `Fs` save/load (limitación documentada) |
| [x] | F1-Núcleo | `include/hpdf_error.h` | header | 219 | `src/error.blood` | Códigos de error |
| [x] | F2-Documento | `include/hpdf_doc.h` | header | 165 | `src/doc.blood` | Estructuras y contratos de `Document`; campos de fuentes/cifrado/outlines/PDF-A diferidos a F3/F5 |
| [x] | F1-Núcleo | `include/hpdf_utils.h` | header | 165 | `src/utils.blood` | Incluye `is_white_space`, `needs_escape`, conversiones numéricas y helpers de bytes/strings |
| [ ] | F5-ExtrasPDF | `include/hpdf_encrypt.h` | header | 157 | `src/encrypt.blood` | Estructuras de cifrado |
| [x] | F2-Documento | `include/hpdf_pages.h` | header | 136 | `src/pages.blood` | `PagesTree`, `PagesNode`, `Page`, getters de estado y gestión de recursos; helpers dependientes de F3/F4/F5 diferidos |
| [ ] | F3-Fuentes | `include/hpdf_font.h` | header | 115 | `src/font.blood` | Estructuras de fuente |
| [ ] | F5-ExtrasPDF | `include/hpdf_annotation.h` | header | 102 | `src/annotation.blood` | Estructuras de anotaciones |
| [ ] | F4-Imágenes | `include/hpdf_image.h` | header | 99 | `src/image.blood` | Estructuras de imagen |
| [x] | F2-Documento | `include/hpdf_catalog.h` | header | 93 | `src/catalog.blood` | API completa de `Catalog` con `ObjRef` para tipos diferidos a F5 |
| [-] | F1-Núcleo | `include/hpdf_list.h` | header | 88 | `N/A` | Estructuras de lista |
| [x] | F1-Núcleo | `include/hpdf_conf.h` | header | 86 | `src/consts.blood` | Tamaños configurables portados; macros C de libc/librería (FOPEN/MALLOC/SIN/COS) sustituidas por `std` de Blood |
| [-] | F1-Núcleo | `include/hpdf_mmgr.h` | header | 85 | `N/A` | Gestor de memoria |
| [x] | F2-Documento | `include/hpdf_gstate.h` | header | 83 | `src/gstate.blood` | `GState` y `GStateStack` con `font_ref: Option<ObjRef>` para F3 |
| [ ] | F5-ExtrasPDF | `include/hpdf_namedict.h` | header | 80 | `src/namedict.blood` | Diccionario de nombres |
| [ ] | F5-ExtrasPDF | `include/hpdf_outline.h` | header | 77 | `src/outline.blood` | Marcadores |
| [ ] | F5-ExtrasPDF | `include/hpdf_encryptdict.h` | header | 69 | `src/encrypt.blood` | Diccionario de cifrado |
| [ ] | F5-ExtrasPDF | `include/hpdf_u3d.h` | header | 61 | `src/u3d.blood` | U3D |
| [ ] | F5-ExtrasPDF | `include/hpdf_3dmeasure.h` | header | 57 | `src/u3d.blood` | Medidas 3D |
| [ ] | F5-ExtrasPDF | `include/hpdf_pdfa.h` | header | 54 | `src/pdfa.blood` | PDF/A |
| [x] | F2-Documento | `include/hpdf_info.h` | header | 51 | `src/info.blood` | API `Info` completa; encoding por `Encoder` diferido a F3 |
| [ ] | F5-ExtrasPDF | `include/hpdf_destination.h` | header | 44 | `src/destination.blood` | Destinos |
| [ ] | F5-ExtrasPDF | `include/hpdf_exdata.h` | header | 41 | `src/exdata.blood` | Datos extendidos |
| [x] | F2-Documento | `include/hpdf_ext_gstate.h` | header | 41 | `src/ext_gstate.blood` | `ExtGState` completo con validación y bloqueo solo-lectura |
| [ ] | F5-ExtrasPDF | `include/hpdf_page_label.h` | header | 38 | `src/page_label.blood` | Etiquetas de página |
| [x] | F2-Documento | `include/hpdf_version.h` | header | 10 | `lib.blood` | Constantes `MAJOR_VERSION`/`MINOR_VERSION`/`BUGFIX_VERSION`/`VERSION_TEXT`/`VERSION_ID` |

## Decisiones y limitaciones documentadas de F1

- **`mmgr`/`list` (`[-]`)**: sustituidos por ownership y `Vec<T>` de Blood (decisión permitida por `PROMPT_FASE1.md`); no hay código Blood asociado, pero sus líneas cuentan en el total del monitor por diseño.
- **Referencias indirectas**: se usa `ObjRef { id, gen }` explícito en lugar de `HPDF_Proxy`; la resolución se hace vía `Xref.get_entry_by_id`.
- **Streams**: el modelo de archivo es `MemStream.save_to_file`/`load_from_file` sobre `std.sys.Fs`; no existen streams de callback ni cifrado (F5). Los filtros distintos de Flate se escriben en crudo como en libharu.
- **Objetos**: `PdfDict.write` escribe `Length` directo calculado (PDF válido) en lugar de exigir un objeto `Length` indirecto; `/Filter` se emite como array; hooks de diccionario y `DecodeParms` quedan para fases posteriores.
- **Diferido a otras fases**: rama encoder/Unicode de strings (F3), cifrado RC4/AES (F5), hooks de dictionary write (F2/F4).
- **Hito 1**: PDF mínimo validado estructuralmente en test y externamente con `pdfinfo` (A4, 1 página) y Ghostscript (`EXIT=0`).

## Decisiones y limitaciones documentadas de F2

- **Ownership y referencias indirectas sin punteros C:** `Catalog`, `Info`, `PagesTree` (`PagesNode`/`Page`) y `ExtGState` reservan sus `ObjRef` al crearse mediante `Xref.reserve` y materializan sus diccionarios/streams en `Xref` mediante `Xref.set_obj` al guardar (`save_to_stream`/`get_contents`/`save_to_file`). Esto evita punteros crudos y aliasing mutable manteniendo los mismos IDs deterministas que libharu.
- **Hooks de diccionario (`before_write_fn`):** en lugar de callbacks C sobre `void* attr`, `PagesTree.prepare_and_write_to_xref` y `Page.before_write` ejecutan de forma explícita y tipada el cierre de trazos/texto/estados `q`/`Q` pendientes y el cálculo recursivo de `/Count` y `/Kids`.
- **`GState` y `GStateStack`:** `GState` se almacena por valor en `Vec<GState>` sin `@derive(Copy)` (evita copias implícitas de 188B según `blood lint[large_copy_struct]`) y se consulta por vista (`view GState`).
- **Operadores de página (`page_ops.blood`):** escriben directamente sobre `MemStream` (`std.bytes.Bytes`) sin buffers intermedios de 512B; incluye además helpers de bajo nivel para `TJ`, `ri`, `cs`/`CS`/`sc`/`SC`/`scn`/`SCN` y `set_font_and_size_ref` sin inventar fuentes/encoders de F3.
- **Alcance diferido explícitamente (sin stubs ni módulos de F3–F6):**
  - F3: `Font`, `Encoder`, `Page_TextWidth`, `Page_MeasureText`, `ShowText`/`TextOut`/`TextRect` con métricas y codificación, carga de fuentes Type1/TTF y encoding de `Info`.
  - F4: `Image`, `Load*Image*`, `Page_CreateXObjectFromImage`, `DecodeParms`.
  - F5: `Destination`, `Outline`, `Annotation`, `PageLabel`, `NameDict`, `Shading`, `Encrypt` (RC4/MD5), `PDF/A` y `U3D`.
  - F6: fuentes y mapas CJK.
- **Hito 2:** PDF multipágina (2 páginas: A4 Portrait + Letter Landscape con `CropBox`, `ExtGState`, curvas Bézier, círculo, elipse, arco, clipping `W`/`n`, patrones `d`, colores RGB/CMYK/Gray, metadatos `/Info` con fecha UTC y compresión Flate) validado estructuralmente (`xref`/`startxref`/`%%EOF`) y externamente con `pdfinfo` (`Pages: 2`, `PDF version: 1.6`, `Title`) y Ghostscript (`gs -sDEVICE=nullpage`, `EXIT=0`, `stderr` vacío).
- **Ciclo de vida del documento:** `Document.has_doc()` exige handle válido + documento activo + catálogo válido + error limpio (como `HPDF_HasDoc`); `free_doc` deja el handle válido pero inactivo (`HPDF_FreeDoc`), `free_doc_all` además limpia compresión/error (`HPDF_FreeDocAll`) y `new_doc` preserva el modo de compresión como libharu.

## Extensión propia fuera de `upstream/libharu` (no cuenta en las 141.058 L)

No forma parte del inventario de libharu ni de los totales del monitor (el script solo lee filas de tipo `core`, `cjk` o `header`):

- **F7-Lector (pendiente):** parser/lector y actualizador de PDFs existentes (xref, objetos, `/Pages`, streams, actualización incremental). libharu no implementa lectura de PDF.
- **AES (opcional, pendiente):** libharu solo implementa cifrado RC4/ARC4 + MD5 de 128 bits; AES sería una extensión nueva.
