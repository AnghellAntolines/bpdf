# Prompt de ejecución — Fase 6 (`F6-CJK`) de `bpdf`

Trabajas en `/mnt/datos-ntfs/Proyectos/bpdf`, un paquete Blood puro que porta `upstream/libharu` a Blood sin dependencias externas. Las Fases 1 (`F1-Núcleo`), 2 (`F2-Documento`), 3 (`F3-Fuentes`), 4 (`F4-Imágenes`) y 5 (`F5-ExtrasPDF`) ya están implementadas, auditadas y verificadas (89 pruebas pasando); ahora debes completar **solo la Fase 6 (`F6-CJK`)**.

## Objetivo único

Completar **solo la Fase 6 (`F6-CJK`)** del plan: **100.077 líneas** repartidas en **8 filas** de `PORT_PROGRESS.md` (8 `.c` CJK, sin headers propios). Los totales deben coincidir con `python3 scripts/port_status.py --phase F6`.

- `src/hpdf_fontdef_cns.c` (474 L) -> `src/cjk/fontdef_cns.blood`
- `src/hpdf_fontdef_cnt.c` (326 L) -> `src/cjk/fontdef_cnt.blood`
- `src/hpdf_fontdef_jp.c` (1.907 L) -> `src/cjk/fontdef_jp.blood`
- `src/hpdf_fontdef_kr.c` (1.575 L) -> `src/cjk/fontdef_kr.blood`
- `src/hpdf_encoder_cns.c` (36.366 L) -> `src/cjk/encoder_cns.blood`
- `src/hpdf_encoder_cnt.c` (15.312 L) -> `src/cjk/encoder_cnt.blood`
- `src/hpdf_encoder_jp.c` (16.132 L) -> `src/cjk/encoder_jp.blood`
- `src/hpdf_encoder_kr.c` (27.985 L) -> `src/cjk/encoder_kr.blood`

Al terminar:

- El monitor debe mostrar `F6-CJK` al **100,00%** (`100077/100077`, `8/8 archivos`) **solo si realmente está portado y probado**.
- `python3 scripts/port_status.py --strict` debe terminar con código 0 y `TOTAL libharu` al **100,00%**.
- Las 8 filas de F6 deben quedar en `[x]` (o `[~]` con explicación exacta si algo queda a medias; ver regla de honestidad).
- `blood check`, `blood lint` y `blood test` deben pasar con código 0 y las **89 pruebas actuales** de F1–F5 deben seguir pasando.
- Debe existir un test de **Hito 6** que registre fuentes y encoders CJK reales en un `Document`, genere PDFs con texto japonés, coreano, chino simplificado y chino tradicional, y los valide estructuralmente y, si están disponibles, con `pdfinfo`/`gs`/`pdftotext`, sin dejar archivos temporales en el repositorio.
- La API pública de `include/hpdf.h` para CJK debe quedar expuesta en `lib.blood` sin romper firmas F1–F5.

## Antes de tocar nada: leer y verificar

1. Lee completos `AGENTS.md`, `PLAN.md`, `PORT_PROGRESS.md` (incluidas las secciones **“Decisiones y limitaciones documentadas de F1/F2/F3/F4/F5”**), `PROMPT_FASE1.md`..`PROMPT_FASE5.md` y los módulos Blood existentes en `src/` y `lib.blood`.
2. Localiza el binario de Blood: `command -v blood`; si no está en el `PATH` de tu shell, usa `$HOME/.blood/bin/blood`. Ejecuta `blood --version` y `blood guide`. Si no existe, **detente y repórtalo**; no inventes ni simules verificaciones.
3. Ejecuta:
   - `python3 scripts/port_status.py --phase F6` → debe mostrar el estado inicial `0/100077` y `(0/8 archivos)`.
   - `python3 scripts/port_status.py --strict` → debe salir con código 0.
   - `blood check && blood lint && blood test` → deben pasar las **89 pruebas actuales** antes de empezar.
4. Revisa los 8 fuentes upstream de F6 en `upstream/libharu/src/` (solo lectura), sus tablas estáticas (`HPDF_CID_Width`, `HPDF_UnicodeMap_Rec`, `HPDF_CidRange_Rec`, `JWW_LINE_HEAD_*`, `NOTDEF_RANGE`, etc.), las funciones `HPDF_Use*Fonts`/`HPDF_Use*Encodings`, y los demos `upstream/libharu/demo/{jp_font_demo.c,jp_text_demo.c,kr_font_demo.c,kr_text_demo.c,cns_font_demo.c,cns_text_demo.c,encoding_list.c}` si existen. Consulta la sintaxis/API real de Blood con `blood guide std`, `blood map --sig 'std.*<clave>*'` y `blood show --docs <símbolo>` cuando dudes. No adivines firmas.

## Estado de partida de F1–F5 (importante)

- **Infraestructura CID/CMap ya disponible (F1–F3):**
  - `src/fontdef.blood` + `src/fontdef_cid.blood` ya definen `FontDef`, `CIDFontDefAttr`, `FontDef.new_cid`, `FontDef.cid_add_widths`, `FontDef.cid_change_style` (`CidFontStyle { bold, italic }`), `CidWidth`, constantes de flags (`FONT_SYMBOLIC`, `FONT_FIXED_WIDTH`, `FONT_SERIF`, `FONT_FOURCE_BOLD`, etc.).
  - `src/encoder.blood` ya define `Encoder`, `CMapEncoderAttr` (`registry`, `ordering`, `supplement`, `writing_mode`, `cmap_range`, `notdef_range`, `code_space_range`, `jww_line_head`, `unicode_array`, `uid_offset`, `xuid`), `CidRange`, `UnicodeMapEntry`, `Encoder.new_cmap`, `init_cmap_attr`, `add_cmap`, `add_notdef_range`, `add_code_space_range`, `set_unicode_array`, `add_jww_line_head`, `check_jww_line_head`, `to_cid`, `to_unicode`, `encode_text`, `write_to_dict`/`write`, etc. Revisa cómo se implementan `CMapEncoder_ToCID`, `CMapEncoder_GetUnicode`, `ByteType` y `ParseText` antes de portar tablas.
  - `src/font_cid.blood` y `src/fontdef_cid.blood` implementan el emisor `Type0`/`CIDFontType0` (`/Encoding`, `/DescendantFonts`, `/CIDSystemInfo`, `/W`, `/ToUnicode`, `/BaseFont`, estilos sintéticos, `write_to_xref`) y `Document.get_font` ya crea `Font.new_type0` cuando `FontDef.def_type == .Cid`.
  - `src/doc.blood` tiene `Document.fontdefs`, `Document.encoders`, `Document.register_font_def`, `Document.get_font_def_idx`, `Document.get_font`, `Document.get_encoder_idx`, `Document.get_encoder`, `Document.find_encoder_idx`, y las funciones `HPDF_Use*Fonts`/`HPDF_Use*Encodings` quedan pendientes de F6. `lib.blood` ya expone `use_utf_encodings`; úsalo como patrón para las funciones CJK.
  - **Callbacks/inicialización diferidos de F3:** `FontDef.new_cid` deja `def_type == .Uninitialized` y `Encoder.new_cmap` deja `encoder_type == .Uninitialized`; `Document.get_font_def`/`get_font` y `Encoder.ensure_initialized` deben quedar conectados para ejecutar las inicializaciones CJK de F6 sin romper F1–F5.
- **F5 no debe romperse:** todas las pruebas de anotaciones, PDF/A, cifrado, U3D, U3D/ExData, etc. deben seguir pasando. `package.blood` debe conservar `deps: []` y `upstream/libharu/` no se toca.

## Reglas obligatorias (no negociables)

- **Cero dependencias externas:** `package.blood` debe conservar `deps: []`. No toques `package.blood`/`package.lock`. Todo se implementa en Blood puro apoyado únicamente en `std`. Las tablas CJK deben quedar embebidas en los `.blood` finales (como constantes/arrays Blood); si usas un script generador para extraerlas de `upstream/libharu/src/*.c`, el paquete no debe depender de `upstream/` ni de Python en tiempo de ejecución/pruebas, y el script no debe modificar `scripts/port_status.py` ni `upstream/`.
- **No toques `upstream/libharu/`** (solo lectura). Fuente de verdad del porte.
- **No implementes F7 ni AES** ni el lector/parser de PDFs existentes. No inventes tablas, fuentes, encoders ni stubs que simulen funcionalidad. Si alguna tabla o función de un archivo upstream queda sin portar, baja la fila a `[~]` y explica exactamente qué falta y por qué.
- **Portado directo y transparente** desde los `.c` de libharu, idiomático para Blood, priorizando `std.bytes.Bytes`, slices `[u8]`, `Vec<T>`, arrays constantes y `Copy` cuando aplique, sin capas opacas innecesarias. Las tablas grandes deben conservar los mismos valores (CID, anchos, Unicode, rangos CMap, code space, notdef, JWW) y el mismo orden/comportamiento que upstream.
- **Reglas de sintaxis Blood (v0.0.28):** `pub`/`priv` explícitos; **no uses `let mut`** (los locales son mutables hasta ser prestados; escribe `let`); sin `;` final; `//` y `///` para comentarios (no `/* */`); `fails { Error }` para errores; `Vec` está en el preludio; `loop`, `for i in 0..n`, `if x is .Some(v)`; `get_view`/`get_cloned` en lugar de `get`; `?` para propagar fallos; para valores esperados con error usa `try expr`/`catch`. Antes de escribir un helper reutilizable, compruébalo en `std` con `blood map --sig 'std.*<clave>*'`.
- **Rendimiento y tamaño:** las tablas CJK son ~100.000 líneas; evita copias innecesarias en runtime (pasa slices `[CidWidth]`/`[CidRange]`/`[UnicodeMapEntry]` a las funciones de carga en lugar de reconstruir arrays por elemento), usa arrays constantes y capacidad predimensionada, y no dupliques tablas equivalentes. Vigila el límite de tamaño/compilación de Blood y reporta si necesitas dividir tablas por archivo, sin cambiar las rutas de `PORT_PROGRESS.md`.
- **Honestidad de estado (crítica):**
  - No marques `[x]` sin pruebas reales de lo que se afirma.
  - Si algo queda parcial o diferido, marca `[~]` y explica con precisión en la fila y en la sección de limitaciones.
  - Actualiza `PORT_PROGRESS.md` tras cada módulo, con notas concretas por fila y una sección de decisiones/limitaciones de F6 al final.
  - La API pública de `include/hpdf.h` debe quedar realmente expuesta en `lib.blood` (no solo métodos internos); revisa que no falten wrappers como en auditorías previas.
  - No modifiques `scripts/port_status.py`, `PLAN.md`, `AGENTS.md`, `PROMPT_FASE1.md`..`PROMPT_FASE6.md`, `upstream/` ni borres tests existentes para “arreglar” fallos.

## API pública esperada de F6 (`include/hpdf.h`)

Expón en `lib.blood` (con nombres idiomáticos Blood y manteniendo el estilo de `use_utf_encodings`/wrappers existentes; documenta cualquier adaptación de firma por ownership/slices):

- **Registro de fuentes CJK en `Document`:**
  - `use_jp_fonts(doc)` (`HPDF_UseJPFonts`): registra `MS-Gothic`, `MS-Gothic,Bold`, `MS-Gothic,Italic`, `MS-Gothic,BoldItalic`, `MS-PGothic` (+Bold/Italic/BoldItalic), `MS-Mincho` (+Bold/Italic/BoldItalic), `MS-PMincho` (+Bold/Italic/BoldItalic). 16 fuentes.
  - `use_kr_fonts(doc)` (`HPDF_UseKRFonts`): registra `DotumChe`, `Dotum`, `BatangChe`, `Batang`, cada una con `,Bold`, `,Italic`, `,BoldItalic`. 16 fuentes.
  - `use_cns_fonts(doc)` (`HPDF_UseCNSFonts`): registra `SimSun` y `SimHei`, cada una con `,Bold`, `,Italic`, `,BoldItalic`. 8 fuentes.
  - `use_cnt_fonts(doc)` (`HPDF_UseCNTFonts`): registra `MingLiU`, `MingLiU,Bold`, `MingLiU,Italic`, `MingLiU,BoldItalic`. 4 fuentes.
  - Deben funcionar con `get_font(doc, "MS-Mincho", Some("90ms-RKSJ-H"))`, `get_font(doc, "SimSun", Some("GBK-EUC-H"))`, etc., y con `get_font(doc, nombre, None)` si el flujo upstream lo permite; conserva la semántica de `Document.get_font_def`/`register_font_def` (duplicados, errores, validación).
- **Registro de encoders CJK en `Document`:**
  - `use_jp_encodings(doc)` (`HPDF_UseJPEncodings`): `90ms-RKSJ-H`, `90ms-RKSJ-V`, `90msp-RKSJ-H`, `EUC-H`, `EUC-V`.
  - `use_kr_encodings(doc)` (`HPDF_UseKREncodings`): `KSCms-UHC-H`, `KSCms-UHC-HW-H`, `KSCms-UHC-HW-V`, `KSC-EUC-H`, `KSC-EUC-V`.
  - `use_cns_encodings(doc)` (`HPDF_UseCNSEncodings`): `GBK-EUC-H`, `GBK-EUC-V`, `GB-EUC-H`, `GB-EUC-V`.
  - `use_cnt_encodings(doc)` (`HPDF_UseCNTEncodings`): `ETen-B5-H`, `ETen-B5-V`.
  - Deben quedar accesibles vía `get_encoder(doc, nombre)`/`set_current_encoder` y funcionar al escribir texto con `show_text`/`text_out`/`text_rect`/`measure_text` y al generar `/ToUnicode`.
- **Tipos/errores:** reutiliza `FontDef`, `Encoder`, `CidWidth`, `CidRange`, `UnicodeMapEntry`, `WritingMode`, `EncoderType.DoubleByte`, `Error.InvalidEncoder`/`UnsupportedFontType`/etc. existentes; añade constantes/errores solo si upstream los requiere, sin romper los existentes.

## Orden de trabajo recomendado para F6

Después de cada bloque ejecuta `blood check && blood lint && blood test` y actualiza `PORT_PROGRESS.md` (puedes usar `[~]` mientras trabajas y cambiar a `[x]` solo al pasar las pruebas).

### Bloque 1 — Definiciones de fuentes CJK (`fontdef_*.blood`)

1. **`src/cjk/fontdef_cns.blood`**: arrays `SIMSUN_W_ARRAY`, `SIMHEI_W_ARRAY` (`CidWidth` con centinela `0xFFFF`), inicializadores `SimSun_Init`/`SimHei_Init` (bbox, flags, `cid_add_widths`, `def_type=.Cid`, `valid=true`), variantes `Bold`/`Italic`/`BoldItalic` con `cid_change_style`, y `use_cns_fonts`.
2. **`src/cjk/fontdef_cnt.blood`**: `MING_LIU_W_ARRAY`, `MingLiU_Init` y variantes, `use_cnt_fonts`.
3. **`src/cjk/fontdef_jp.blood`**: `MS_GOTHIC_W_ARRAY`, `MS_PGOTHIC_W_ARRAY`, `MS_MINCHO_W_ARRAY`, `MS_PMINCHO_W_ARRAY`, inicializadores con bbox/flags exactos, variantes de estilo y `use_jp_fonts`.
4. **`src/cjk/fontdef_kr.blood`**: `DOTUMCHE_W_ARRAY`, `DOTUM_W_ARRAY`, `BATANGCHE_W_ARRAY`, `BATANG_W_ARRAY`, inicializadores con bbox/flags exactos, variantes y `use_kr_fonts`.

Verifica que cada fuente registrada tiene `FontDef.base_font` con el nombre exacto, `def_type == .Cid`, `valid == true`, `widths`/`dw`/`dw2` y flags/bbox idénticos a upstream, y que `Bold`/`Italic` aplican `cid_change_style` sobre una copia/instancia independiente (sin mutar la base compartida).

### Bloque 2 — Tablas CMap y encoders CJK (`encoder_*.blood`)

5. **`src/cjk/encoder_jp.blood`**: `CP932_UNICODE_ARRAY`, `EUC_UNICODE_ARRAY`, `CMAP_ARRAY_90ms_RKSJ_H`, `CMAP_ARRAY_90msp_RKSJ_H`, `CMAP_ARRAY_90ms_RKSJ_V`, `CMAP_ARRAY_EUC_H`, `CMAP_ARRAY_EUC_V`, `JWW_LINE_HEAD_SJIS`, `JWW_LINE_HEAD_EUC`, notdefs, `RKSJ_IsLeadByte`/`RKSJ_IsTrialByte`/`RKSJ_AddCodeSpaceRange`, `EUC_IsLeadByte`/`EUC_IsTrialByte`/`EUC_AddCodeSpaceRange`, inicializadores `MS_RKSJ_H_Init`/`MSP_RKSJ_H_Init`/`MS_RKSJ_V_Init`/`EUC_H_Init`/`EUC_V_Init` y `use_jp_encodings`. Conserva `registry="Adobe"`, `ordering="Japan1"`, `supplement` exacto, `writing_mode` vertical en `-V`, `encoder_type=.DoubleByte`, y JWW line heads.
6. **`src/cjk/encoder_kr.blood`**: `CP949_UNICODE_ARRAY`, `KSC_EUC_UNICODE_ARRAY`, `CMAP_ARRAY_KSCms_UHC_H`, `CMAP_ARRAY_KSCms_UHC_HW_H`, `CMAP_ARRAY_KSCms_UHC_HW_V`, `CMAP_ARRAY_KSC_EUC_H`, `CMAP_ARRAY_KSC_EUC_V`, notdefs, code space ranges, inicializadores y `use_kr_encodings`. Conserva `Adobe`/`Korea1`, `supplement`, modos verticales y notdefs exactos.
7. **`src/cjk/encoder_cns.blood`**: `CP936_UNICODE_ARRAY`, `EUC_CN_UNICODE_ARRAY`, `CMAP_ARRAY_GBK_EUC_H`, `CMAP_ARRAY_GBK_EUC_V`, `CMAP_ARRAY_GB_EUC_H`, `CMAP_ARRAY_GB_EUC_V`, notdefs, code space ranges, inicializadores y `use_cns_encodings`. Conserva `Adobe`/`GB1`, `supplement` y diferencias H/V exactas.
8. **`src/cjk/encoder_cnt.blood`**: `CP950_UNICODE_ARRAY`, `CMAP_ARRAY_ETen_B5_H`, `CMAP_ARRAY_ETen_B5_V`, notdef, code space range, inicializadores `ETen_B5_H_Init`/`ETen_B5_V_Init` y `use_cnt_encodings`. Conserva `Adobe`/`CNS1`, `supplement` y modo vertical.

Las tablas deben usar exactamente las estructuras Blood existentes (`CidRange`, `UnicodeMapEntry`, `CidWidth`) y los mismos valores/orden que upstream. Comprueba los límites de rangos (`0xFFFF` en `CidWidth`, `0xFFFF` en mapas Unicode, rangos notdef/code space) y la conversión `to_cid`/`to_unicode`/`byte_type` para bytes lead/trail, incluyendo JWW line head y texto vertical.

### Bloque 3 — Integración y API pública

9. **`src/doc.blood` / `lib.blood`:**
   - Conecta las inicializaciones diferidas de `FontDef` CID y `Encoder` CMap (por nombre o por tabla de inicializadores) al registrar/obtener fuentes y encoders; mantén intactas las firmas F1–F5.
   - Expón `use_jp_fonts`, `use_kr_fonts`, `use_cns_fonts`, `use_cnt_fonts`, `use_jp_encodings`, `use_kr_encodings`, `use_cns_encodings`, `use_cnt_encodings` en `lib.blood` (siguiendo `use_utf_encodings`) y añade doc comments.
   - Verifica que `get_font_def`/`get_font`/`get_encoder`/`set_current_encoder`/`page_set_font_and_size`/`show_text*`/`text_out`/`text_rect`/`page_text_width`/`page_measure_text` funcionan con fuentes y encoders CJK registrados, sin romper UTF-8, Base14, TTF, Type1, imágenes, F5, etc.
   - Revisa la serialización `Type0`/`CIDFontType0`: `/Encoding` con nombre CMap predefinido, `/CIDSystemInfo` (Registry/Ordering/Supplement), `/W` con los anchos CID de la fuente, `/DW`/`/DW2`, `ToUnicode` si upstream lo emite para `HPDF_ENCODER_TYPE_DOUBLE_BYTE`, y `/BaseFont` correcto; valida que el PDF sea estructuralmente válido.

### Bloque 4 — Hito 6

10. Añade tests en los módulos F6 o `lib.blood` (sin crear módulos F7 ni tocar los existentes fuera de lo necesario):
    - Tests unitarios por cada tabla/familia: anchos CID representativos y estilos (`Bold`/`Italic`/`BoldItalic`), `to_cid`/`to_unicode`/`byte_type`/línea vertical/JWW en JP, KR, CNS y CNT; nombres exactos de fuentes/encoders registrados; errores por encoder/fuente no registrados.
    - **Hito 6:** generar PDFs reales (idealmente uno por idioma: JP, KR, CNS, CNT, o un PDF multipágina con fuentes `MS-Mincho`/`MS-Gothic`, `Batang`, `SimSun`, `MingLiU` y encoders `90ms-RKSJ-H`, `KSCms-UHC-H`, `GBK-EUC-H`, `ETen-B5-H`) con texto CJK de cada juego de caracteres, `show_text`/`text_out`/`text_rect`, y validar estructuralmente `/Type /Font /Subtype /Type0`, `/Encoding /<CMap>`, `/CIDSystemInfo`, `/DescendantFonts`, `/CIDFontType0`, `/W`, `/ToUnicode` (si aplica), `xref`/`trailer`/`startxref` exacto y `%%EOF`.
    - Validación externa si está disponible: `/usr/bin/pdfinfo` (páginas/tamaño/versión), `/usr/bin/gs -q -dNOPAUSE -dBATCH -sDEVICE=nullpage` (exit 0 y `stderr` vacío si soporta las fuentes CMap predefinidas), `/usr/bin/pdftotext` si extrae texto CJK correctamente (no falles el test por limitaciones de fuentes no embebidas de poppler; documenta el resultado real) y `pdftoppm` si aplica. Usa `TempDir` con `provide { std.sys.Host }` y no dejes archivos temporales en el repositorio.

## Verificación final (obligatoria, en este orden)

Ejecuta y conserva la salida literal de:

1. `python3 scripts/port_status.py --strict` → código 0, `TOTAL libharu` al 100,00%.
2. `python3 scripts/port_status.py --phase F6` → `100.00% | Portado: 100077/100077 | (8/8 archivos)` (o el estado honesto con `[~]` si queda algo diferido y explicado).
3. `blood check`
4. `blood lint` → `0 lint findings`.
5. `BLOOD_NO_VERDICT_CACHE=1 blood test` → código 0, indicando tests ejecutados/pasados (no solo caché), con las 89 pruebas previas + las nuevas de F6 pasando.

## Informe final para auditoría

Al terminar entrega un informe breve y verificable con:

1. Archivos Blood creados/modificados en `src/cjk/` y qué fuentes upstream porta cada uno, indicando si alguna tabla se generó con script y cómo se garantiza que los valores coinciden.
2. Filas de `PORT_PROGRESS.md` cambiadas y estado final de cada una, con notas de lo diferido si aplica.
3. Salida literal (o resumen fiel) de los 5 comandos de verificación con su código de salida y el número de tests ejecutados/pasados.
4. Resultado del Hito 6 y validación externa (`pdfinfo`/`gs`/`pdftotext`/`pdftoppm`) si se ejecutó, incluyendo cualquier limitación observada con fuentes CJK no embebidas.
5. Decisiones de diseño, desviaciones respecto a libharu y limitaciones encontradas (tamaño de tablas, tiempos de compilación, `supplement`, estilos sintéticos, etc.).
6. Cualquier pendiente o bloqueo, indicando el error exacto y por qué no se marcó `[x]`.
