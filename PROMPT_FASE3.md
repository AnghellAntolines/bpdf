# Prompt de ejecución — Fase 3 (`F3-Fuentes`) de `bpdf`

Trabajas en `/mnt/datos-ntfs/Proyectos/bpdf`, un paquete Blood puro que porta `upstream/libharu` a Blood sin dependencias externas. Las Fases 1 (`F1-Núcleo`) y 2 (`F2-Documento`) ya están implementadas, auditadas y verificadas; ahora debes completar **solo la Fase 3 (`F3-Fuentes`)**.

## Objetivo único

Completar **solo la Fase 3 (`F3-Fuentes`)** del plan: **13.888 líneas** repartidas en **14 filas** de `PORT_PROGRESS.md` (11 `.c` + 3 `.h`):

- `.c` (13.049 L):
  - `src/hpdf_fontdef.c` (59 L) -> `src/fontdef.blood`
  - `src/hpdf_fontdef_base14.c` (4.508 L) -> `src/fontdef_base14.blood`
  - `src/hpdf_fontdef_type1.c` (521 L) -> `src/fontdef_type1.blood`
  - `src/hpdf_fontdef_tt.c` (2.362 L) -> `src/fontdef_tt.blood`
  - `src/hpdf_fontdef_cid.c` (197 L) -> `src/fontdef_cid.blood`
  - `src/hpdf_font.c` (231 L) -> `src/font.blood`
  - `src/hpdf_font_type1.c` (394 L) -> `src/font_type1.blood`
  - `src/hpdf_font_tt.c` (408 L) -> `src/font_tt.blood`
  - `src/hpdf_font_cid.c` (1.090 L) -> `src/font_cid.blood`
  - `src/hpdf_encoder.c` (3.002 L) -> `src/encoder.blood`
  - `src/hpdf_encoder_utf.c` (277 L) -> `src/encoder_utf.blood`
- `.h` (839 L):
  - `include/hpdf_fontdef.h` (406 L) -> `src/fontdef.blood`
  - `include/hpdf_encoder.h` (318 L) -> `src/encoder.blood`
  - `include/hpdf_font.h` (115 L) -> `src/font.blood`

Al terminar:

- El monitor debe mostrar `F3-Fuentes` al **100,00%** (`13888/13888`, `14/14 archivos`) **solo si realmente está portado y probado**.
- Las 14 filas de F3 deben quedar en `[x]` (o `[~]` con explicación exacta si algo queda a medias; ver regla de honestidad abajo).
- `python3 scripts/port_status.py --strict` debe terminar con código 0.
- `blood check`, `blood lint` y `blood test` deben pasar con código 0.
- Debe existir un test de **Hito 3** que escriba texto real con fuentes estándar Base14 (Helvetica, Times, Courier, etc.), genere un PDF válido y lo valide estructuralmente y, si están disponibles, con `pdfinfo`/`gs`/`pdftotext`.

## Antes de tocar nada: leer y verificar

1. Lee completos `AGENTS.md`, `PLAN.md`, `PORT_PROGRESS.md` (incluidas las secciones **“Decisiones y limitaciones documentadas de F1”** y **“Decisiones y limitaciones documentadas de F2”**), `PROMPT_FASE1.md`, `PROMPT_FASE2.md` y los módulos Blood existentes en `src/` y `lib.blood`.
2. Localiza el binario de Blood: `command -v blood`; si no está en el `PATH` de tu shell, usa `$HOME/.blood/bin/blood`. Ejecuta `blood --version` y `blood guide`. Si no existe, **detente y repórtalo**; no inventes ni simules verificaciones.
3. Ejecuta:
   - `python3 scripts/port_status.py --phase F3` → debe mostrar el estado inicial `0/13888` y `(0/14 archivos)`.
   - `python3 scripts/port_status.py --strict` → debe salir con código 0.
   - `blood check && blood lint && blood test` → deben pasar las **42 pruebas actuales** de F1+F2 antes de empezar.
4. Revisa los fuentes upstream de F3 en `upstream/libharu/src/` e `include/` (solo lectura), y consulta la sintaxis/API real de Blood con `blood guide std`, `blood map --sig 'std.*<clave>*'` y `blood show --docs <símbolo>` cuando dudes. No adivines firmas.

## Estado de partida de F1/F2 (importante)

- F1 aporta `error.blood`, `types.blood`, `consts.blood`, `utils.blood`, `streams.blood`, `objects.blood`, `xref.blood`.
- F2 aporta `catalog.blood`, `info.blood`, `gstate.blood`, `ext_gstate.blood`, `pages.blood`, `page_ops.blood`, `doc.blood` y la API pública en `lib.blood`.
- Puntos de integración preparados en F1/F2 que F3 debe completar **sin romper los tests existentes**:
  - `PdfObj.string` / `PdfObj.write` tienen la rama de `HPDF_Encoder`/Unicode diferida a F3 (`objects.blood`, `include/hpdf_string.c`).
  - `Info.set_attr` tiene el encoding por `Encoder` diferido a F3 (`info.blood`).
  - `Page_TextWidth`, `Page_MeasureText`, `ShowText`/`ShowTextNextLine`/`ShowTextNextLineEx`, `TextOut`, `TextRect` y la rama de métricas/codificación de `page_ops.blood` están diferidas a F3; ahora deben implementarse usando `Font`, `FontDef` y `Encoder`.
  - `Page.set_font_and_size_ref` y `GState.font_ref: Option<ObjRef>` son el puente de bajo nivel de F2; F3 debe añadir la API completa `HPDF_Page_SetFontAndSize`/`HPDF_Page_GetCurrentFont` con `Font` real, manteniendo compatibilidad o actualizando los tests de forma justificada.
  - `Document` tiene diferidos a F3: `HPDF_GetFont`, `HPDF_GetEncoder`, `HPDF_Doc_FindFontDef`, `HPDF_Doc_RegisterFontDef`, `HPDF_GetFontDef`, `HPDF_Doc_FindEncoder`, `HPDF_Doc_RegisterEncoder`, `HPDF_GetCurrentEncoder`, `HPDF_SetCurrentEncoder`, `LoadType1FontFromFile`, `LoadTTFontFromFile`, `LoadTTFontFromFile2`, `LoadTTFontFromMemory`, `GetTTFontDefFromFile`.
  - `lib.blood` debe ampliar la superficie pública con las funciones/tipos F3 de `include/hpdf.h`.
- Si necesitas ampliar módulos de F1/F2 (por ejemplo hooks de escritura de fuentes, `string` con encoder, `GState` con `Font`, `Page` con fuentes reales), hazlo de forma mínima e idiomática, con tests, y actualiza las notas de las filas afectadas en `PORT_PROGRESS.md`.

## Reglas obligatorias (no negociables)

- **Cero dependencias externas:** `package.blood` debe conservar `deps: []`. No toques `package.blood`/`package.lock`.
- **No toques `upstream/libharu/`** (solo lectura). Fuente de verdad del porte.
- **No implementes F4, F5 ni F6.** En particular, no implementes imágenes (F4), anotaciones/outlines/cifrado/PDF-A/U3D/shading (F5) ni tablas/fuentes CJK (F6). Si `include/hpdf.h` o `doc.blood` referencian esas fases, deja la superficie mínima necesaria y documenta el diferido; no crees módulos falsos ni stubs que simulen funcionalidad.
- **Portado directo y transparente** desde los `.c`/`.h` de libharu, idiomático para Blood, priorizando `std.bytes.Bytes`, slices `[u8]`, `Vec<T>`, tipos `Copy` cuando aplique y cero copias innecesarias. Nada de capas opacas innecesarias.
- **Reglas de sintaxis Blood (v0.0.28)**: `pub`/`priv` explícitos; **no uses `let mut`** (los locales son mutables hasta ser prestados; escribe `let`); sin `;` final; `//` y `///` para comentarios (no `/* */`); `fails { Error }` para errores; `Vec` está en el preludio; `loop`, `for i in 0..n`, `if x is .Some(v)`; `get_view`/`get_cloned` en lugar de `get`; `?` para propagar fallos; para valores esperados con error usa `try expr`/`catch`. Antes de escribir un helper reutilizable, compruébalo en `std` con `blood map --sig 'std.*<clave>*'`.
- **Honestidad de estado (crítica, aprendida de las auditorías de F1/F2):**
  - No marques `[x]` sin pruebas reales de lo que se afirma.
  - Si algo queda parcial o diferido a otra fase, marca `[~]` o, si es una desviación deliberada permitida, deja `[x]` **solo si** la nota de la fila y la sección de limitaciones lo explican con precisión.
  - No dejes la sección de pendientes vacía si hay capacidades de la fase sin portar.
  - Actualiza `PORT_PROGRESS.md` tras cada módulo, con notas concretas por fila y una sección de decisiones/limitaciones de F3 al final.
  - La API pública de `include/hpdf.h` debe quedar realmente expuesta (no solo métodos internos); revisa que no falten wrappers F3 como ocurrió en la auditoría de F2.
- **No modifiques** `scripts/port_status.py`, `PLAN.md`, `AGENTS.md`, `PROMPT_FASE1.md`, `PROMPT_FASE2.md` ni `upstream/` salvo que sea imprescindible; si detectas un error, repórtalo. No borres tests para “arreglar” fallos.

## Orden de trabajo recomendado para F3

Después de cada bloque ejecuta `blood check && blood lint && blood test` y actualiza `PORT_PROGRESS.md` (puedes usar `[~]` mientras trabajas y cambiar a `[x]` solo al pasar las pruebas).

### Bloque 1 — Núcleo de definiciones de fuente y encoders

1. **`src/encoder.blood`** (`include/hpdf_encoder.h` + `src/hpdf_encoder.c`, 3.002+318 L):
   - Estructuras base de `HPDF_Encoder_Rec`, tipos (`EncoderType`, `ByteType`), tablas de codificación estándar de libharu (WinAnsi, MacRoman, ISO8859-1..16, MSCP1250..1258, KOI8-R, etc. según `hpdf_encoder.c`).
   - API: `GetType`, `GetByteType`, `GetUnicode`, `GetWritingMode`, `SetParseText`, tablas de anchos/CMap, funciones de codificación/decodificación usadas por fuentes.
   - `encoder_utf` (`src/hpdf_encoder_utf.c`, 277 L) -> `src/encoder_utf.blood`: soporte UTF-8/UTF-16 según upstream.
   - Tests de ida/vuelta para caracteres ASCII, acentuados y límites; verifica tablas contra upstream.

2. **`src/fontdef.blood`** (`include/hpdf_fontdef.h` + `src/hpdf_fontdef.c`, 59+406 L):
   - Tipo base `FontDef` (`HPDF_FontDef_Rec`), flags, `FontDefType`, validación, inicialización y liberación/ownership.
   - Estructuras de métricas (`HPDF_FontDef` widths, bbox, ascent, descent, cap_height, x_height, stem_v, flags, etc. según header upstream).
   - Tests de construcción/validación.

3. **`src/fontdef_base14.blood`** (`src/hpdf_fontdef_base14.c`, 4.508 L):
   - Métricas estándar Base14: Helvetica, Helvetica-Bold/Oblique/BoldOblique, Times-Roman/Bold/Italic/BoldItalic, Courier y variantes, Symbol, ZapfDingbats (las 14 fuentes de libharu).
   - Las tablas de anchos/encodings/códigos pueden generarse con un script reproducible desde `upstream/libharu/src/hpdf_fontdef_base14.c`, pero el archivo Blood final debe contener los datos completos y compilables sin dependencias externas.
   - API de creación/definición de cada fuente, `GetFontDef`/`FontDef_New` equivalente y tests de métricas conocidas (p. ej. anchos de caracteres, bbox, ascent/descent).

### Bloque 2 — Tipos de fuente (Type1, TrueType, CID)

4. **`src/fontdef_type1.blood`** (`src/hpdf_fontdef_type1.c`, 521 L):
   - Carga/parseo de fuentes Type1 `.afm`/`.pfb` desde archivo/memoria según libharu, validación de cabecera AFM, métricas y creación de `FontDef`.
   - Tests con datos embebidos pequeños o fixtures generados en el test (sin dependencias externas); cubre errores `InvalidAfmHeader`, `InvalidCharMetricsData`, etc.

5. **`src/fontdef_tt.blood`** (`src/hpdf_fontdef_tt.c`, 2.362 L):
   - Parser TrueType/OpenType: tablas `head`, `hhea`, `hmtx`, `cmap`, `name`, `OS/2`, `post`, `maxp`, `loca`, `glyf`, etc. según upstream; métricas y flags de incrustación.
   - API de carga desde archivo/memoria y tests con un TTF mínimo embebido/generado en test; maneja errores TTF (`TtfInvalidFormat`, `TtfInvalidCmap`, `TtfMissingTable`, etc.).
   - No implementes fuentes CJK (F6); el parser general puede soportar lo que haga `hpdf_fontdef_tt.c` sin tablas CJK.

6. **`src/fontdef_cid.blood`** (`src/hpdf_fontdef_cid.c`, 197 L):
   - Definición base `FontDef` CID (usada por `font_cid` y F6 sin implementar tablas CJK).
   - Tests de estructura/validación.

### Bloque 3 — Instancias de fuente y escritura/render

7. **`src/font.blood`** (`include/hpdf_font.h` + `src/hpdf_font.c`, 231+115 L):
   - Instancia `Font` en documento (`HPDF_Font_Rec`): referencia a `FontDef`, `Encoder`, tipo (`Type1`, `TT`, `Type0`, CID), nombre local/registro en `Document`, `Validate`, `GetFontName`, `GetEncodingName`, etc.
   - Integración con `Document` (listas/registro de `fontdef`/`encoder`/`font`, búsqueda y `GetFont`/`GetEncoder`).

8. **`src/font_type1.blood`** (`src/hpdf_font_type1.c`, 394 L):
   - Comportamiento de fuentes Type1 en escritura PDF: objeto `/Font`, `/Widths`, `/FirstChar`/`/LastChar`, `/FontDescriptor`, `/Encoding`, incrustación si aplica según libharu.
   - Tests de objeto PDF generado.

9. **`src/font_tt.blood`** (`src/hpdf_font_tt.c`, 408 L):
   - Objeto `/Font` TrueType simple: métricas, `/Widths`, descriptor, `/Encoding`/`/ToUnicode` según upstream.
   - Tests de serialización.

10. **`src/font_cid.blood`** (`src/hpdf_font_cid.c`, 1.090 L):
    - Fuentes CID/Type0: `/Subtype /Type0`, `/Encoding /Identity-H` o CMap según upstream, `/DescendantFonts`, `/CIDFontType2`, `/W`, `/DW`, `/ToUnicode`, etc.
    - Tests de estructura y escritura; las tablas CJK concretas quedan para F6.

### Bloque 4 — Integración con F2 (texto, Info, Document, Page)

11. Completar en `src/objects.blood`, `src/info.blood`, `src/gstate.blood`, `src/pages.blood`, `src/page_ops.blood` y `src/doc.blood` las ramas F3 diferidas:
    - `PdfObj.string`/`write` con `Encoder` (literal/hex, UTF-16BE cuando corresponda).
    - `Info.set_attr` con encoder.
    - `GState` con `Font` real (referencia/handle) y `Page.set_font_and_size` completo; conserva la API existente si necesita compatibilidad.
    - `Page.text_width` y `Page.measure_text`; `Page.show_text`/`show_text_next_line`/`show_text_next_line_ex`/`text_out`/`text_rect` con métricas reales, codificación, wordwrap/align si upstream lo implementa.
    - `Document`: `GetFont` (Base14 y alias de nombres estándar), `GetEncoder`, `GetCurrentEncoder`/`SetCurrentEncoder`, `GetFontDef`/`RegisterFontDef`/`FindFontDef`, `RegisterEncoder`/`FindEncoder`, carga Type1/TTF desde archivo/memoria, y `GetTTFontDefFromFile`; maneja errores y listas de fuentes/encoders.
    - Actualiza los tests de F2 afectados y añade tests F3; no rompas Hito 1/2 (42 pruebas actuales).

### Bloque 5 — API pública F3 y Hito 3

12. **`lib.blood`**:
    - Expón la API pública F3 de `include/hpdf.h`: `get_font`, `get_encoder`, `get/set_current_encoder`, `load_type1_font_from_file`, `load_ttfont_from_file`, `load_ttfont_from_file2`, `load_ttfont_from_memory`, `get_ttfont_def_from_file`, `page_text_width`, `page_measure_text`, `page_show_text`, `page_show_text_next_line`, `page_show_text_next_line_ex`, `page_text_out`, `page_text_rect`, `page_set_font_and_size`, `page_show_text_array` (si upstream la expone), getters de fuente/encoder y tipos/constantes F3 (`Font`, `FontDef`, `Encoder`, etc.).
    - Mantén intactas las firmas públicas F1/F2 existentes y actualiza solo lo necesario; añade tests de uso desde la API pública.

13. **Hito 3** (test en módulos F3 o archivo de tests del paquete, sin crear módulos F4–F6):
    - Genera un PDF válido de al menos 1 página (idealmente 2) con texto real usando fuentes Base14 estándar (por ejemplo Helvetica con `page_set_font_and_size`, `page_begin_text`, `page_text_out`/`page_show_text_next_line`, varias cadenas con acentos si el encoder lo soporta) y metadatos `/Info`.
    - Valida estructuralmente cabecera, `/Font`, `/Encoding`/`/Widths` o `/DescendantFonts`, `/Contents`, `xref`, `trailer`, `startxref` exacto y `%%EOF`.
    - Valida externamente si está disponible: `pdfinfo` (páginas/tamaño/versión), `gs -q -dNOPAUSE -dBATCH -sDEVICE=nullpage` (exit 0, stderr vacío) y, si existe, `pdftotext` para comprobar que el texto extraído contiene las cadenas esperadas. Usa `TempDir` con `provide { std.sys.Host }` y no dejes archivos temporales en el repositorio.

## Verificación final (obligatoria, en este orden)

Ejecuta y conserva la salida literal de:

1. `python3 scripts/port_status.py --strict` → código 0, sin advertencias de desfase.
2. `python3 scripts/port_status.py --phase F3` → `100.00% | Portado: 13888/13888 | (14/14 archivos)` (o el estado honesto con `[~]` si queda algo diferido y explicado).
3. `blood check`
4. `blood lint` → `0 lint findings`.
5. `BLOOD_NO_VERDICT_CACHE=1 blood test` → código 0, indicando tests ejecutados/pasados (no solo caché).

## Informe final para auditoría

Al terminar entrega un informe breve y verificable con:

1. Archivos Blood creados/modificados y qué fuentes de libharu porta cada uno.
2. Filas de `PORT_PROGRESS.md` cambiadas y estado final de cada una, con notas de lo diferido si aplica.
3. Salida literal (o resumen fiel) de los 5 comandos de verificación con su código de salida y el número de tests ejecutados/pasados.
4. Resultado del Hito 3 y validación externa (`pdfinfo`/`gs`/`pdftotext`) si se ejecutó.
5. Decisiones de diseño, desviaciones respecto a libharu y limitaciones encontradas.
6. Cualquier pendiente o bloqueo, indicando el error exacto y por qué no se marcó `[x]`.
