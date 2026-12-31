# Prompt de ejecución — Fase 4 (`F4-Imágenes`) de `bpdf`

Trabajas en `/mnt/datos-ntfs/Proyectos/bpdf`, un paquete Blood puro que porta `upstream/libharu` a Blood sin dependencias externas. Las Fases 1 (`F1-Núcleo`), 2 (`F2-Documento`) y 3 (`F3-Fuentes`) ya están implementadas, auditadas y verificadas (62 pruebas pasando); ahora debes completar **solo la Fase 4 (`F4-Imágenes`)**.

## Objetivo único

Completar **solo la Fase 4 (`F4-Imágenes`)** del plan: **2.493 líneas** repartidas en **5 filas** de `PORT_PROGRESS.md` (4 `.c` + 1 `.h`):

- `.c` (2.394 L):
  - `src/hpdf_image.c` (664 L) -> `src/image.blood`
  - `src/hpdf_image_png.c` (724 L) -> `src/image_png.blood`
  - `src/hpdf_doc_png.c` (210 L) -> `src/image_png.blood`
  - `src/hpdf_image_ccitt.c` (796 L) -> `src/image_ccitt.blood`
- `.h` (99 L):
  - `include/hpdf_image.h` (99 L) -> `src/image.blood`

Al terminar:

- El monitor debe mostrar `F4-Imágenes` al **100,00%** (`2493/2493`, `5/5 archivos`) **solo si realmente está portado y probado**.
- Las 5 filas de F4 deben quedar en `[x]` (o `[~]` con explicación exacta si algo queda a medias; ver regla de honestidad abajo).
- `python3 scripts/port_status.py --strict` debe terminar con código 0.
- `blood check`, `blood lint` y `blood test` deben pasar con código 0 y las **62 pruebas actuales** de F1–F3 deben seguir pasando.
- Debe existir un test de **Hito 4** que inserte imágenes reales (raw/RGB, JPEG, PNG y 1-bit/CCITT), genere un PDF válido y lo valide estructuralmente y, si están disponibles, con `pdfinfo`/`gs`/`pdfimages` (o equivalente) y sin dejar archivos temporales en el repositorio.
- La API pública de `include/hpdf.h` para imágenes debe quedar realmente expuesta en `lib.blood` (no solo métodos internos).

## Antes de tocar nada: leer y verificar

1. Lee completos `AGENTS.md`, `PLAN.md`, `PORT_PROGRESS.md` (incluidas las secciones **“Decisiones y limitaciones documentadas de F1/F2/F3”**), `PROMPT_FASE1.md`, `PROMPT_FASE2.md`, `PROMPT_FASE3.md` y los módulos Blood existentes en `src/` y `lib.blood`.
2. Localiza el binario de Blood: `command -v blood`; si no está en el `PATH` de tu shell, usa `$HOME/.blood/bin/blood`. Ejecuta `blood --version` y `blood guide`. Si no existe, **detente y repórtalo**; no inventes ni simules verificaciones.
3. Ejecuta:
   - `python3 scripts/port_status.py --phase F4` → debe mostrar el estado inicial `0/2493` y `(0/5 archivos)`.
   - `python3 scripts/port_status.py --strict` → debe salir con código 0.
   - `blood check && blood lint && blood test` → deben pasar las **62 pruebas actuales** de F1+F2+F3 antes de empezar.
4. Revisa los fuentes upstream de F4 en `upstream/libharu/src/` e `include/` (solo lectura), los demos `upstream/libharu/demo/{raw_image_demo.c,image_demo.c,png_demo.c,jpeg_demo.c}` y los assets `upstream/libharu/demo/{images,pngsuite,rawimage}` (solo lectura), y consulta la sintaxis/API real de Blood con `blood guide std`, `blood map --sig 'std.*<clave>*'` y `blood show --docs <símbolo>` cuando dudes. No adivines firmas.

## Estado de partida de F1/F2/F3 (importante)

- F1 aporta `error.blood`, `types.blood`, `consts.blood`, `utils.blood`, `streams.blood`, `objects.blood`, `xref.blood`.
  - `streams.blood` ya tiene `STREAM_FILTER_DCT_DECODE` y `STREAM_FILTER_CCITT_DECODE` y el mecanismo de filtros; el contenido DCT/CCITT se escribe en crudo (passthrough), como en libharu.
  - `objects.blood` modela `PdfDict`/`PdfObj`/`ObjRef`; `DecodeParms` está diferido a F4.
- F2 aporta `catalog.blood`, `info.blood`, `gstate.blood`, `ext_gstate.blood`, `pages.blood`, `page_ops.blood`, `doc.blood` y la API pública en `lib.blood`.
  - Existen los puentes `Page.create_xobject_as_white_rect`, `Page.execute_xobject_ref`, `Page.draw_image_ref`, `Document.create_xobject_as_white_rect` y el registro de recursos `/XObject` en `Page.xobjects_res`/`Page.dict`.
  - `doc.blood` tiene los wrappers de carga de fuentes y la serialización de documentos en `xref`; las imágenes se cargan en `xref` como diccionarios stream indirectos.
- F3 no debe romperse; los tests de fuentes/texto/UTF-8/Base14/TTF/Type1 deben seguir pasando.
- Puntos de integración F4 a completar de forma mínima e idiomática:
  - `Document`: `HPDF_LoadPngImageFromMem`, `HPDF_LoadPngImageFromFile`, `HPDF_LoadPngImageFromFile2`, `HPDF_LoadJpegImageFromFile`, `HPDF_LoadJpegImageFromMem`, `HPDF_LoadRawImageFromFile`, `HPDF_LoadRawImageFromMem`, `HPDF_Image_LoadRaw1BitImageFromMem` (según `include/hpdf.h` y `src/hpdf_doc.c`/`src/hpdf_doc_png.c`), con `COMP_IMAGE` aplicando `FlateDecode` a la imagen y a su `SMask` cuando corresponda.
  - `Page`/`page_ops`: `Page_CreateXObjectFromImage` (Form XObject con recurso `/Im1`, `BBox`, `Matrix`, `q`/`cm`/`Do`/`Q` y `zoom` según upstream), `Page_DrawImage` real (no solo el puente `draw_image_ref`), y `Page_ExecuteXObject` con validación de objeto XObject.
  - `objects.blood`: soporte de `/DecodeParms` en diccionarios stream (necesario para `/CCITTFaxDecode` con `/K`, `/Columns`, `/Rows`, `/BlackIs1`, etc.) sin romper `/Filter` array existente.
  - `lib.blood`: exponer los tipos/constantes/funciones públicas F4 de `include/hpdf.h` (ver abajo) manteniendo intactas las firmas públicas F1–F3 existentes.

## Reglas obligatorias (no negociables)

- **Cero dependencias externas:** `package.blood` debe conservar `deps: []`. No toques `package.blood`/`package.lock`. **No uses el paquete externo `image` ni libpng/zlib/fax externos**; todo se implementa en Blood puro apoyado únicamente en `std` (`std.bytes`, `std.compress.deflate`, `std.sys.Fs`, etc.).
- **No toques `upstream/libharu/`** (solo lectura). Fuente de verdad del porte.
- **No implementes F5 ni F6.** No implementes anotaciones, outlines, destinos, page labels, NameDict, shading, cifrado, PDF/A, U3D, medidores 3D, ICC/OutputIntent ni tablas/fuentes CJK (F6). No implementes imágenes inline `BI`/`ID`/`EI` (upstream 2.4.6 las marca “not implemented yet”). Si `include/hpdf.h` referencia esas fases, deja la superficie mínima necesaria y documenta el diferido; no crees módulos falsos ni stubs que simulen funcionalidad.
- **Portado directo y transparente** desde los `.c`/`.h` de libharu, idiomático para Blood, priorizando `std.bytes.Bytes`, slices `[u8]`, `Vec<T>`, tipos `Copy` cuando aplique y cero copias innecesarias. Nada de capas opacas innecesarias.
- **Nota específica de PNG:** `upstream/libharu/src/hpdf_image_png.c` es un envoltorio sobre `libpng` (no implementa el decodificador PNG en C). Como este proyecto prohíbe dependencias externas, porta el comportamiento observable de libharu a un **decodificador/escritor PNG nativo en Blood** sobre `std.compress.deflate`/`std.bytes`: firma PNG, chunks `IHDR`/`PLTE`/`tRNS`/`IDAT`/`IEND` con CRC, descompresión zlib y reconstrucción de filtros PNG (None/Sub/Up/Average/Paeth), tipos de color 0/2/3/4/6, profundidades 1/2/4/8/16 (16 bits reducido a 8 como `png_set_strip_16`), paleta e indexado, transparencia `tRNS`/alpha a `SMask` (`DeviceGray`), e interlazado Adam7 si upstream lo soporta. Si algún caso raro de PNG no se puede cubrir, manifiestalo honestamente en `PORT_PROGRESS.md` y tests; no lo ocultes.
- **Nota específica de CCITT:** `hpdf_image_ccitt.c` incluye su propio codificador Fax3/Fax4 (tablas TIFFFaxWhite/Black, `HPDF_Stream_CcittToStream`) y `HPDF_Image_Load1BitImageFromMem`/`HPDF_Image_LoadRaw1BitImageFromMem`; pórtalo directo a Blood, sin librería externa.
- **Nota específica de JPEG/raw:** `hpdf_image.c` parsea cabecera JPEG (SOF0/1/2/9, componentes 1/3/4, `DeviceGray`/`DeviceRGB`/`DeviceCMYK` + `/Decode` para CMYK) y copia el JPEG original con `/Filter /DCTDecode`; raw admite `DeviceGray`/`DeviceRGB`/`DeviceCMYK`, 8 bpc en FromFile y 1/2/4/8 bpc en FromMem con el cálculo de tamaño exacto de upstream (`width*height / (8/bpc) + 0.876`).
- **Reglas de sintaxis Blood (v0.0.28)**: `pub`/`priv` explícitos; **no uses `let mut`** (los locales son mutables hasta ser prestados; escribe `let`); sin `;` final; `//` y `///` para comentarios (no `/* */`); `fails { Error }` para errores; `Vec` está en el preludio; `loop`, `for i in 0..n`, `if x is .Some(v)`; `get_view`/`get_cloned` en lugar de `get`; `?` para propagar fallos; para valores esperados con error usa `try expr`/`catch`. Antes de escribir un helper reutilizable, compruébalo en `std` con `blood map --sig 'std.*<clave>*'`.
- **Honestidad de estado (crítica, aprendida de las auditorías de F1/F2/F3):**
  - No marques `[x]` sin pruebas reales de lo que se afirma.
  - Si algo queda parcial o diferido a otra fase, marca `[~]` o deja `[x]` **solo si** la nota de la fila y la sección de limitaciones lo explican con precisión.
  - No dejes la sección de pendientes vacía si hay capacidades de la fase sin portar.
  - Actualiza `PORT_PROGRESS.md` tras cada módulo, con notas concretas por fila y una sección de decisiones/limitaciones de F4 al final.
  - La API pública de `include/hpdf.h` debe quedar realmente expuesta (no solo métodos internos); revisa que no falten wrappers F4 como ocurrió en auditorías previas.
  - Usa `Decimal`/`f32` solo donde corresponda; no inventes validaciones que cambien la API pública sin justificarlo.
- **No modifiques** `scripts/port_status.py`, `PLAN.md`, `AGENTS.md`, `PROMPT_FASE1.md`, `PROMPT_FASE2.md`, `PROMPT_FASE3.md` ni `upstream/` salvo que sea imprescindible; si detectas un error, repórtalo. No borres tests para “arreglar” fallos.

## API pública esperada de F4 (`include/hpdf.h` + `include/hpdf_image.h`)

Expón en `lib.blood` (con nombres idiomáticos Blood y manteniendo el estilo de los wrappers existentes; documenta cualquier adaptación de firma por ownership/slices):

- Carga desde documento:
  - `load_png_image_from_mem(doc, buffer)`, `load_png_image_from_file(doc, filename)`, `load_png_image_from_file2(doc, filename)` (esta última con carga diferida/`_FILE_NAME` como upstream).
  - `load_jpeg_image_from_file(doc, filename)`, `load_jpeg_image_from_mem(doc, buffer)`.
  - `load_raw_image_from_file(doc, filename, width, height, color_space)`, `load_raw_image_from_mem(doc, buffer, width, height, color_space, bits_per_component)`.
  - `image_load_raw1bit_image_from_mem(doc, buffer, width, height, line_width, black_is1, top_is_first)` (`HPDF_Image_LoadRaw1BitImageFromMem`).
- Operaciones sobre `Image`:
  - `image_add_smask(image, smask)` (`HPDF_Image_AddSMask`).
  - `image_get_size(image)` -> `Point`/`(f32, f32)`, `image_get_size2(image)` equivalente devolviendo `Point`/`(f32,f32)`, `image_get_width(image)`, `image_get_height(image)`.
  - `image_get_bits_per_component(image)`, `image_get_color_space(image)`.
  - `image_set_color_mask(image, rmin, rmax, gmin, gmax, bmin, bmax)` (`HPDF_Image_SetColorMask`).
  - `image_set_mask_image(image, mask_image)` (`HPDF_Image_SetMaskImage`).
  - `image_set_mask`, `image_set_color_space`, `image_set_rendering_intent` si el tipo/dict de imagen lo requiere según `hpdf_image.h`.
- Página/operadores:
  - `page_draw_image(page, image, x, y, width, height)` (`HPDF_Page_DrawImage`).
  - `page_create_xobject_from_image(doc, page, rect, image, zoom)` (`HPDF_Page_CreateXObjectFromImage`).
  - `page_execute_xobject` / puente equivalente para ejecutar XObject validado (`HPDF_Page_ExecuteXObject`), conservando `page_draw_image_ref`/`page_execute_xobject_ref` de F2.
- Tipos/constantes: `Image` (handle/registro en `Document` equivalente a `HPDF_Dict` XObject), `ColorSpace` ya existente (`DeviceGray`/`DeviceRgb`/`DeviceCmyk`), errores de imagen (`InvalidImage`, `InvalidPngImage`, `InvalidJpegData`, `UnsupportedJpegFormat`, `InvalidColorSpace`, `InvalidBitPerComponent`, `LibpngError`, `CannotGetPallet`, `MissingFileNameEntry`, etc. comprueba que existan en `src/error.blood`; si faltan, agrégalos al enum/mapeo con su código upstream sin romper códigos existentes).

> Nota: `HPDF_LoadPngImageFromFile2` en upstream usa carga diferida con `_FILE_NAME` y callbacks `before_write`/`after_write`; en Blood puedes modelarlo explícitamente al serializar o dentro de `Document`/`PdfDict`, pero no uses callbacks C ni stubs: debe producir el PDF correcto y estar cubierto por tests.

## Orden de trabajo recomendado para F4

Después de cada bloque ejecuta `blood check && blood lint && blood test` y actualiza `PORT_PROGRESS.md` (puedes usar `[~]` mientras trabajas y cambiar a `[x]` solo al pasar las pruebas).

### Bloque 1 — Núcleo de imágenes, JPEG y raw (`src/image.blood`)

1. **`src/image.blood`** (`include/hpdf_image.h` + `src/hpdf_image.c`, 664+99 L):
   - Tipe `Image`/estructura de imagen (referencia indirecta `ObjRef` al XObject stream, `PdfDict`/datos de diccionario, validación `Subtype /Image`, compatibilidad con `Page.xobjects_res`).
   - Parseo de cabecera JPEG (`FFD8`, búsqueda de SOF `FFC0/FFC1/FFC2/FFC9`, `Width`/`Height`/`BitsPerComponent`/`ColorSpace`, `/Decode` para CMYK) y carga desde archivo y memoria con `/Filter /DCTDecode`, copiando los bytes JPEG tal cual.
   - Carga raw desde archivo (8 bpc, `DeviceGray`/`DeviceRGB`/`DeviceCMYK`, validación de tamaño exacto) y desde memoria (1/2/4/8 bpc, cálculo de tamaño exacto upstream, rechazo de colorspace/bpc inválidos).
   - `Image.validate`, getters (`GetSize`, `GetSize2`, `GetWidth`, `GetHeight`, `GetBitsPerComponent`, `GetColorSpace`), setters (`SetMask`, `SetMaskImage`, `SetColorMask`, `AddSMask`, `SetColorSpace`, `SetRenderingIntent`).
   - Tests con fixtures sintéticos embebidos (`[u8]`) para JPEG mínimo/cabecera inválida, raw de todos los colorspaces/bpc, getters/setters y errores (`InvalidImage`, `InvalidJpegData`, `UnsupportedJpegFormat`, `InvalidColorSpace`, `InvalidBitPerComponent`).

### Bloque 2 — PNG nativo (`src/image_png.blood`)

2. **`src/image_png.blood`** (`src/hpdf_image_png.c` + `src/hpdf_doc_png.c`, 724+210 L):
   - Decodificador PNG puro en Blood (sin libpng ni paquetes externos): firma/CRC, `IHDR`, `PLTE`, `tRNS`, `IDAT`, `IEND`, inflado zlib con `std.compress.deflate` (o helper `std` verificado con `blood map --sig 'std.compress.*'`), filtros por scanline (None/Sub/Up/Average/Paeth) y soporte de color types 0/2/3/4/6, bit depths 1/2/4/8/16 (strip 16 a 8), paleta e índice, alpha/tRNS -> `SMask` (`DeviceGray` stream XObject con `Width`/`Height`/`BitsPerComponent`), interlazado Adam7 si es viable.
   - Carga desde memoria/archivo (`load_png_image_from_mem`, `load_png_image_from_file`) y variante diferida `load_png_image_from_file2` (`_FILE_NAME`/materialización antes de escribir); integración con `COMP_IMAGE` (FlateDecode en imagen y SMask).
   - Replica la lógica de `LoadPngImageFromStream` de `hpdf_doc_png.c`: errores `InvalidPngImage`, `LibpngError`/`CannotGetPallet`, `MissingFileNameEntry` según corresponda (mapeados a `Error` del proyecto), y respeto de `Image` features (paleta, SMask, bits).
   - Tests con PNG sintéticos generados en el test (CRC/zlib propios, 1x1/2x2 Gray/RGB/RGBA/Palette/tRNS/16-bit/interlaced si se implementa) y con fixtures reales de `upstream/libharu/demo/pngsuite/` si existen; cubre errores de firma/CRC/IDAT truncado y carga File2.

### Bloque 3 — CCITT Fax y 1-bit (`src/image_ccitt.blood`)

3. **`src/image_ccitt.blood`** (`src/hpdf_image_ccitt.c`, 796 L):
   - Portar el codificador Fax3/Fax4 de libharu (tablas TIFFFaxWhiteCodes/BlackCodes, estados/base, `HPDF_Stream_CcittToStream`, codificación 1D/2D, `top_is_first`, `line_width`) y las funciones `Image_Load1BitImageFromMem`/`Image_LoadRaw1BitImageFromMem`.
   - Diccionario de imagen 1-bit: `ColorSpace /DeviceGray`, `BitsPerComponent 1`, `Width`, `Height`, stream CCITT; con `COMP_IMAGE` aplicar `/Filter /CCITTFaxDecode` y `/DecodeParms << /K -1 /Columns width /Rows height /BlackIs1 ... >>` (integración con `objects.blood`).
   - Tests con imágenes 1-bit sintéticas (filas negras/blancas/patrones, `line_width`, `black_is1`, `top_is_first` invertido), validando bytes CCITT generados y que un PDF con esa imagen se renderiza/valida externamente si hay `gs`/`pdfimages`.

### Bloque 4 — Integración F2 (`objects`, `pages`, `page_ops`, `doc`, `lib`)

4. **`src/objects.blood`**: añadir escritura de `/DecodeParms` a `PdfDict`/stream (para CCITT y futuros filtros), manteniendo `/Filter` array y el formato PDF válido; actualizar tests de streams existentes sin romperlos.
5. **`src/pages.blood` / `src/page_ops.blood`**:
   - Implementar `Page.create_xobject_from_image` equivalente a `HPDF_Page_CreateXObjectFromImage` (Form XObject stream con `/Resources` `/ProcSet [/PDF /ImageC]`, `/XObject << /Im1 image_ref >>`, `/BBox`, `/Matrix`, `FormType 1`, `Subtype /Form`, `Type /XObject`, stream `q`, `zoom ? width 0 0 height 0 0 cm : 1 0 0 1 0 0 cm`, `/Im1 Do`, `Q`), creación del objeto en xref y registro de recurso XObject en la página.
   - Implementar `Page.draw_image(page, image, x, y, width, height)` con `gsave` + `Concat(width,0,0,height,x,y)` + `ExecuteXObject` validado + `grestore`; conservar `draw_image_ref` de F2.
   - Validar XObject/Imagen antes de `Do` (`InvalidObject`/`PageInvalidXObject` como upstream).
6. **`src/doc.blood`**:
   - Implementar wrappers de carga de imágenes (`load_png_image_from_mem/file/file2`, `load_jpeg_image_from_file/mem`, `load_raw_image_from_file/mem`, `load_raw1bit_image_from_mem`) creando el XObject stream en `doc.xref`, con `COMP_IMAGE` aplicando FlateDecode a imagen/SMask y manejo de `File2` diferido.
   - `Document` debe poder localizar/registrar imágenes si el diseño lo requiere para `Page.create_xobject_from_image`/`draw_image`; mantén `free_doc`/`free_doc_all` y serialización idempotente.
7. **`lib.blood`**:
   - Exponer toda la API pública F4 de `include/hpdf.h` listada arriba, más constantes/tipos necesarios (`Image`, etc.), manteniendo intactas las firmas F1–F3. Añade tests de uso desde la API pública.

### Bloque 5 — Hito 4 y verificación externa

8. **Hito 4** (test en módulos F4 o `lib.blood`, sin crear módulos F5/F6):
   - Generar un PDF válido de al menos 1 página (idealmente 2) con texto F3 y varias imágenes: raw RGB/Gray, JPEG real (usa `upstream/libharu/demo/images/` o fixture sintético embebido), PNG con transparencia/paleta y una imagen 1-bit/CCITT, además de un Form XObject creado con `Page.create_xobject_from_image` (`zoom` true/false).
   - Validar estructuralmente: cabecera `%PDF-`, `/Subtype /Image`, `/Width`, `/Height`, `/ColorSpace`, `/BitsPerComponent`, `/Filter` (`/DCTDecode`, `/FlateDecode`, `/CCITTFaxDecode`), `/DecodeParms`, `/SMask`/`/Mask`, `/XObject`, `/Resources`, `/Contents`, `xref`, `trailer`, `startxref` exacto y `%%EOF`.
   - Validación externa si está disponible: `pdfinfo` (páginas/tamaño/versión), `gs -q -dNOPAUSE -dBATCH -sDEVICE=nullpage` (exit 0, stderr vacío), `pdfimages -list` o `pdftoppm`/`pdftotext` si existe, comprobando dimensiones/tipo de imagen y que el texto F3 sigue extrayéndose. Usa `TempDir` con `provide { std.sys.Host }` y no dejes archivos temporales en el repositorio.

## Verificación final (obligatoria, en este orden)

Ejecuta y conserva la salida literal de:

1. `python3 scripts/port_status.py --strict` → código 0, sin advertencias de desfase.
2. `python3 scripts/port_status.py --phase F4` → `100.00% | Portado: 2493/2493 | (5/5 archivos)` (o el estado honesto con `[~]` si queda algo diferido y explicado).
3. `blood check`
4. `blood lint` → `0 lint findings`.
5. `BLOOD_NO_VERDICT_CACHE=1 blood test` → código 0, indicando tests ejecutados/pasados (no solo caché), con las 62 pruebas previas + las nuevas de F4 pasando.

## Informe final para auditoría

Al terminar entrega un informe breve y verificable con:

1. Archivos Blood creados/modificados y qué fuentes de libharu porta cada uno.
2. Filas de `PORT_PROGRESS.md` cambiadas y estado final de cada una, con notas de lo diferido si aplica.
3. Salida literal (o resumen fiel) de los 5 comandos de verificación con su código de salida y el número de tests ejecutados/pasados.
4. Resultado del Hito 4 y validación externa (`pdfinfo`/`gs`/`pdfimages`/`pdftotext`) si se ejecutó.
5. Decisiones de diseño, desviaciones respecto a libharu y limitaciones encontradas (en especial PNG nativo vs libpng y carga diferida `File2`).
6. Cualquier pendiente o bloqueo, indicando el error exacto y por qué no se marcó `[x]`.
