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
| [x] | F1-Núcleo | `src/hpdf_string.c` | core | 214 | `src/objects.blood` | Literal/hex con escape y rama UTF-16BE (`StringEncoded`/`string_with_encoder`) con `Encoder` en F3; cifrado diferido a F5 |
| [x] | F1-Núcleo | `src/hpdf_binary.c` | core | 120 | `src/objects.blood` | Objeto `binary` |
| [x] | F1-Núcleo | `src/hpdf_direct.c` | core | 74 | `src/objects.blood` | Objetos directos |
| [x] | F1-Núcleo | `src/hpdf_array.c` | core | 366 | `src/objects.blood` | `add/insert/from_box/clear/get_view/len`; referencias indirectas con `ObjRef` en vez de `Proxy` |
| [x] | F1-Núcleo | `src/hpdf_dict.c` | core | 520 | `src/objects.blood` | `add/get_view/remove/find_index/find_key_by_ref` y streams con `/Filter` array; hooks de escritura adaptados a métodos explícitos en F2; `DecodeParms` diferido a F4 |
| [x] | F1-Núcleo | `src/hpdf_xref.c` | core | 356 | `src/xref.blood` | Tabla `xref`, `startxref`, trailer `/Size`, `/Prev`, `reserve`/`set_obj` para slots indirectos; cifrado diferido a F5 |
| [x] | F2-Documento | `src/hpdf_catalog.c` | core | 385 | `src/catalog.blood` | `/Catalog`, `/Pages`, `PageLayout`, `PageMode`, `ViewerPreferences`, `OpenAction` ref, `PageLabels` `Nums`, `Names`/`Outlines` refs y tests; constructores F5 diferidos |
| [x] | F2-Documento | `src/hpdf_info.c` | core | 172 | `src/info.blood` | Metadatos `/Info`, formateo/validación `Date` PDF, `set_attr_with_encoder` (UTF-16BE vía `Encoder` en F3) y tests |
| [x] | F2-Documento | `src/hpdf_pages.c` | core | 2402 | `src/pages.blood` | `PagesTree`/`PagesNode`/`Page`, `/Kids`/`/Count`/`/Parent`, cajas, herencia, rotación, zoom, `TextWidth`/`MeasureText`/`page_fonts`/`used_font_codes` (F3), `create_xobject_as_white_rect` y tests; imágenes a F4, anotaciones/destinos/3D a F5 |
| [x] | F2-Documento | `src/hpdf_page_operator.c` | core | 2930 | `src/page_ops.blood` | Operadores gráficos, `set_slide_show`, multi-stream, texto F3 completo (`set_font_and_size`/`show_text`/`show_text_array`/`show_text_next_line*`/`text_out`/`text_rect`) + variantes `_raw` F2 y tests; imágenes F4 y shading F5 diferidos |
| [x] | F2-Documento | `src/hpdf_gstate.c` | core | 122 | `src/gstate.blood` | `GState` y `GStateStack`, valores por defecto, `save`/`restore`, límite `LIMIT_MAX_GSTATE`, `font_ref` + `font_idx` hacia `Page.page_fonts` (sin buffers binarios) y tests |
| [x] | F2-Documento | `src/hpdf_ext_gstate.c` | core | 153 | `src/ext_gstate.blood` | `/ExtGState` (`CA`, `ca`, `BM`), validación de rangos, bloqueo solo-lectura tras `gs` y tests |
| [x] | F2-Documento | `src/hpdf_doc.c` | core | 2469 | `src/doc.blood` | `Document`: ciclo de vida (`new_doc`/`free_doc`/`free_doc_all`/`close`), versión PDF, compresión, `/Pages`, `Catalog`/`Info`/`ExtGState`, gestión F3 (`get_font`/`get_encoder`/`load_type1`/`load_tt*`/`use_utf_encodings`, metadatos codificados y subsetting/escritura en xref) y tests; CJK F6, imágenes F4 y extras F5 diferidos |
| [x] | F3-Fuentes | `src/hpdf_fontdef.c` | core | 59 | `src/fontdef.blood` | `FontDef`, `CharData`, `cleanup`, `free`, `validate` y `clone_lightweight` + tests |
| [x] | F3-Fuentes | `src/hpdf_fontdef_base14.c` | core | 4508 | `src/fontdef_base14.blood` | 14 fuentes estándar Base14 (`Helvetica*`, `Times*`, `Courier*`, `Symbol`, `ZapfDingbats`) con tablas completas y tests |
| [x] | F3-Fuentes | `src/hpdf_fontdef_type1.c` | core | 521 | `src/fontdef_type1.blood` | Parser `.afm`, carga binaria `.pfb` (`Length1`/`Length2`/`Length3`), métricas por Unicode y por glifo + tests reales |
| [x] | F3-Fuentes | `src/hpdf_fontdef_tt.c` | core | 2362 | `src/fontdef_tt.blood` | Parser SFNT/TTF/TTC (`head`/`hhea`/`hmtx`/`loca`/`maxp`/`name`/`OS/2`/`cmap` 0/4/`glyf`), tag subset `HPDFAA` y reconstrucción `glyf` + tests sintéticos y reales |
| [x] | F3-Fuentes | `src/hpdf_fontdef_cid.c` | core | 197 | `src/fontdef_cid.blood` | Definición base `CID` (`new_cid`, `add_widths`, `get_width`, `CidFontStyle`) para fuentes Type0 y CJK F6 + tests |
| [x] | F3-Fuentes | `src/hpdf_font.c` | core | 231 | `src/font.blood` | Instancia `Font`, getters (`FontName`, `EncodingName`, `BBox`, `Ascent`, `Descent`, `XHeight`, `CapHeight`, `UnicodeWidth`), `text_width`/`measure_text` y `ensure_font_descriptor` + tests |
| [x] | F3-Fuentes | `src/hpdf_font_type1.c` | core | 394 | `src/font_type1.blood` | Creación Type1, `TextWidth`/`MeasureText`, `/Widths`, `/Encoding` y serialización `FontFile` en xref + tests |
| [x] | F3-Fuentes | `src/hpdf_font_tt.c` | core | 408 | `src/font_tt.blood` | TrueType single-byte (`tt_mark_code_used`, `TextWidth`/`MeasureText`, `/Widths`, `FontFile2` en xref) + tests |
| [x] | F3-Fuentes | `src/hpdf_font_cid.c` | core | 1090 | `src/font_cid.blood` | Type0 (`CIDFontType0`/`CIDFontType2`), generación stream `/CMap`, `/CIDToGIDMap`, `/ToUnicode`, `TextWidth`/`MeasureText` + tests CID sintéticos y UTF-8 TTF reales |
| [x] | F3-Fuentes | `src/hpdf_encoder.c` | core | 3002 | `src/encoder.blood` | `Encoder` básico/CMap, 1052 pares glifo-Unicode, 28 mapas single-byte (`WinAnsi`/`MacRoman`/`Standard`/`FontSpecific`/`ISO8859-2..16`/`CP1250..1258`/`KOI8-R`), `encode_pdf_string` y `/Differences` + tests |
| [x] | F3-Fuentes | `src/hpdf_encoder_utf.c` | core | 277 | `src/encoder_utf.blood` | CMap `"UTF-8"` multipunto UCS-2/UTF-16BE (`new_utf8_encoder`, `utf8_byte_type_step`, `use_utf_encodings`) + tests |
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
| [x] | F2-Documento | `include/hpdf.h` | header | 1674 | `lib.blood` | API pública completa F1+F2+F3 (documento, catálogo, info, páginas, ext_gstate, fuentes, encoders y operadores de texto métricos) + Hitos 2 y 3; superficie F4–F6 omitida hasta existir sus módulos sin stubs falsos |
| [x] | F1-Núcleo | `include/hpdf_types.h` | header | 635 | `src/types.blood` | 34 enums y structs geométricos/colores (incluye `AnnotFlgs`, `AnnotIntent`, `LineAnnotEndingStyle`, `LineAnnotCapPosition`, `StampAnnotName`) |
| [x] | F1-Núcleo | `include/hpdf_consts.h` | header | 549 | `src/consts.blood` | Constantes de formato/límites/permisos/flags + 238 códigos `COUNTRY_*` y 135 `LANG_*` |
| [x] | F1-Núcleo | `include/hpdf_objects.h` | header | 644 | `src/objects.blood` | Modelo `PdfObj/PdfArray/PdfDict/ObjRef`; `Proxy` y hooks de escritura reemplazados por ownership/`ObjRef` explícito |
| [x] | F3-Fuentes | `include/hpdf_fontdef.h` | header | 406 | `src/fontdef.blood` | `FontDef`, `CharData`, `Type1FontDefAttr`, `TTFontDefAttr`, `CIDFontDefAttr` y estructuras TTF/SFNT |
| [x] | F3-Fuentes | `include/hpdf_encoder.h` | header | 318 | `src/encoder.blood` | `Encoder`, `BasicEncoderAttr`, `CMapEncoderAttr`, `ParseTextRec`, `CidRange` y `UnicodeMapEntry` |
| [x] | F1-Núcleo | `include/hpdf_streams.h` | header | 280 | `src/streams.blood` | `MemStream`, filtros y kinds; FileReader/Writer/Callback modelados con `Fs` save/load (limitación documentada) |
| [x] | F1-Núcleo | `include/hpdf_error.h` | header | 219 | `src/error.blood` | Códigos de error |
| [x] | F2-Documento | `include/hpdf_doc.h` | header | 165 | `src/doc.blood` | Estructuras y contratos de `Document` incluyendo listas de fuentes/fontdefs/encoders de F3; campos F4–F6 diferidos |
| [x] | F1-Núcleo | `include/hpdf_utils.h` | header | 165 | `src/utils.blood` | Incluye `is_white_space`, `needs_escape`, conversiones numéricas y helpers de bytes/strings |
| [ ] | F5-ExtrasPDF | `include/hpdf_encrypt.h` | header | 157 | `src/encrypt.blood` | Estructuras de cifrado |
| [x] | F2-Documento | `include/hpdf_pages.h` | header | 136 | `src/pages.blood` | `PagesTree`, `PagesNode`, `Page`, getters de estado, `UsedFontCode`, métricas de texto F3 y recursos; F4/F5 diferidos |
| [x] | F3-Fuentes | `include/hpdf_font.h` | header | 115 | `src/font.blood` | `FontType`, `Font` y descriptores de instancia de fuente en documento |
| [ ] | F5-ExtrasPDF | `include/hpdf_annotation.h` | header | 102 | `src/annotation.blood` | Estructuras de anotaciones |
| [ ] | F4-Imágenes | `include/hpdf_image.h` | header | 99 | `src/image.blood` | Estructuras de imagen |
| [x] | F2-Documento | `include/hpdf_catalog.h` | header | 93 | `src/catalog.blood` | API completa de `Catalog` con `ObjRef` para tipos diferidos a F5 |
| [-] | F1-Núcleo | `include/hpdf_list.h` | header | 88 | `N/A` | Estructuras de lista |
| [x] | F1-Núcleo | `include/hpdf_conf.h` | header | 86 | `src/consts.blood` | Tamaños configurables portados; macros C de libc/librería (FOPEN/MALLOC/SIN/COS) sustituidas por `std` de Blood |
| [-] | F1-Núcleo | `include/hpdf_mmgr.h` | header | 85 | `N/A` | Gestor de memoria |
| [x] | F2-Documento | `include/hpdf_gstate.h` | header | 83 | `src/gstate.blood` | `GState` y `GStateStack` con `font_ref` y `font_idx` indexado a `Page.page_fonts` |
| [ ] | F5-ExtrasPDF | `include/hpdf_namedict.h` | header | 80 | `src/namedict.blood` | Diccionario de nombres |
| [ ] | F5-ExtrasPDF | `include/hpdf_outline.h` | header | 77 | `src/outline.blood` | Marcadores |
| [ ] | F5-ExtrasPDF | `include/hpdf_encryptdict.h` | header | 69 | `src/encrypt.blood` | Diccionario de cifrado |
| [ ] | F5-ExtrasPDF | `include/hpdf_u3d.h` | header | 61 | `src/u3d.blood` | U3D |
| [ ] | F5-ExtrasPDF | `include/hpdf_3dmeasure.h` | header | 57 | `src/u3d.blood` | Medidas 3D |
| [ ] | F5-ExtrasPDF | `include/hpdf_pdfa.h` | header | 54 | `src/pdfa.blood` | PDF/A |
| [x] | F2-Documento | `include/hpdf_info.h` | header | 51 | `src/info.blood` | API `Info` completa incluyendo codificación UTF-16BE por `Encoder` |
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

## Decisiones y limitaciones documentadas de F3

- **Ownership sin punteros ni copias de fuentes en `GState`:** `GState` conserva únicamente `font_ref: Option<ObjRef>` y `font_idx: Option<u64>`, evitando almacenar buffers o tablas métricas dentro del stack `q`/`Q`. `Page.page_fonts` mantiene copias ligeras (`Font.clone_lightweight`) sin streams binarios (`font_data`/`tt.stream`), mientras los binarios originales viven en `Document.fontdefs`. Al serializar (`internal_save_to_stream`), `sync_used_font_codes` propaga los códigos/Unicode dibujados desde `Page.used_font_codes` hacia `Document.fonts` y `Document.fontdefs` antes de generar `/Widths`, `/CIDToGIDMap`, `/FontDescriptor` y el subset `FontFile2`.
- **Tablas estándar portadas sin dependencias externas:** `src/encoder.blood` contiene los 1.052 pares `UNICODE_GLYPH_NAME_MAP` y los 28 mapas single-byte (`WinAnsiEncoding`, `MacRomanEncoding`, `StandardEncoding`, `FontSpecific`, `ISO8859-2..16`, `CP1250..1258`, `KOI8-R`) extraídos directamente de `upstream/libharu/src/hpdf_encoder.c`; `src/fontdef_base14.blood` incluye las 14 fuentes Base14 completas extraídas de `src/hpdf_fontdef_base14.c`.
- **TrueType/TTC y subsetting:** `src/fontdef_tt.blood` soporta `.ttf` desde disco/memoria y `.ttc` por índice, parsea `head`/`hhea`/`hmtx`/`loca`/`maxp`/`name`/`OS/2`/`cmap` (formatos 0 y 4, plano BMP como en `libharu`) y reconstruye el subconjunto `glyf`/`loca`/`hmtx` con prefijo `HPDFAA`+ y checksums `@overflow(wrap)` idénticos a `libharu`. Subtablas `cmap` no-BMP (>U+FFFF, ej. formato 12) quedan fuera del alcance de `libharu` 2.4.6 (`utf8_state_to_unicode` mapea >U+FFFF a `0x0020`, igual que upstream).
- **Type1 (`.afm`/`.pfb`) y CMap/UTF-8 (`Type0`):** `src/fontdef_type1.blood` + `src/font_type1.blood` cargan métricas `.afm` e incrustan segmentos ASCII/binarios `.pfb` (`Length1`/`Length2`/`Length3`). `src/fontdef_cid.blood`, `src/font_cid.blood` y `src/encoder_utf.blood` cubren toda la maquinaria `Type0`/`CIDFontType0`/`CIDFontType2`, generación de streams `/CMap`, `/ToUnicode`, `/CIDToGIDMap` y codificación UTF-8 a UTF-16BE (`<FEFF...>` en `/Info` vía `PdfObj.StringEncoded` y `<XXXX...>` en streams de página). Las tablas precompiladas CJK (`CNS`/`CNT`/`JP`/`KR`) permanecen diferidas explícitamente a **F6-CJK**.
- **Operadores de texto y alineación:** `Page.text_width`, `Page.measure_text`, `Page.show_text*`, `Page.text_out` y `Page.text_rect` (`Left`/`Right`/`Center`/`Justify` y fallo `PageInsufficientSpace`) coexisten con las variantes `_raw` de F2; en `ShowTextNextLineEx` con fuentes Type0 los operandos numéricos `word_space`/`char_space` se escriben sin hex-codificar.
- **Correcciones de auditoría F3:** las definiciones TrueType no incrustadas conservan `cap_height`/`x_height` calculados desde `glyf` antes de soltar el stream; `/Widths` de fuentes TrueType emite las métricas reales de todos los códigos `[FirstChar, LastChar]` (no solo glifos ya usados); `PdfObj.string_with_encoder` interpreta `str` como UTF-8 y lo mapea a la página de códigos del `Encoder` single-byte (`string_from_bytes_with_encoder` sigue siendo la entrada binaria cruda); `Document.get_font_def` devuelve una copia completa con streams/tablas TTF; y `CIDToGIDMap`/descripciones reutilizan sus referencias en guardados repetidos (serialización idempotente, sin fugas en `xref`). Los callbacks `init_fn` de definiciones CID/CMap sin inicializar quedan para F6-CJK, donde se registran las tablas CJK.
- **Hito 3:** PDF multipágina Base14 (`Helvetica`, `Helvetica-Bold`, `Times-Roman`, `Courier`, tildes en `WinAnsiEncoding` `"Hola bpdf - Café y España"`, `/Title` UTF-8 `"Catálogo de Fuentes F3"`, `TextOut`/`ShowTextNextLine`/`TextRect`) y PDF mixto con fuentes reales incrustadas (`PenguinAttack.ttf` subsetted en `WinAnsiEncoding` + `Type0` `UTF-8`, y Type1 `a010013l.afm`/`.pfb`) validados estructuralmente y externamente con `/usr/bin/pdfinfo`, `/usr/bin/gs -sDEVICE=nullpage` (`stderr` vacío) y `/usr/bin/pdftotext`.

## Extensión propia fuera de `upstream/libharu` (no cuenta en las 141.058 L)

No forma parte del inventario de libharu ni de los totales del monitor (el script solo lee filas de tipo `core`, `cjk` o `header`):

- **F7-Lector (pendiente):** parser/lector y actualizador de PDFs existentes (xref, objetos, `/Pages`, streams, actualización incremental). libharu no implementa lectura de PDF.
- **AES (opcional, pendiente):** libharu solo implementa cifrado RC4/ARC4 + MD5 de 128 bits; AES sería una extensión nueva.
