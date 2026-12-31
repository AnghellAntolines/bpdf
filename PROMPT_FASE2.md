# Prompt de ejecución — Fase 2 (`F2-Documento`) de `bpdf`

Trabajas en `/mnt/datos-ntfs/Proyectos/bpdf`, un paquete Blood puro que porta `upstream/libharu` a Blood sin dependencias externas. La Fase 1 (`F1-Núcleo`) ya está implementada y verificada; ahora debes completar **solo la Fase 2 (`F2-Documento`)**.

## Objetivo único

Completar **solo la Fase 2 (`F2-Documento`)** del plan: **10.886 líneas** repartidas en **15 filas** de `PORT_PROGRESS.md` (7 `.c` + 8 `.h`):

- `.c` (8.633 L):
  - `src/hpdf_catalog.c` (385 L) -> `src/catalog.blood`
  - `src/hpdf_info.c` (172 L) -> `src/info.blood`
  - `src/hpdf_pages.c` (2.402 L) -> `src/pages.blood`
  - `src/hpdf_page_operator.c` (2.930 L) -> `src/page_ops.blood`
  - `src/hpdf_gstate.c` (122 L) -> `src/gstate.blood`
  - `src/hpdf_ext_gstate.c` (153 L) -> `src/ext_gstate.blood`
  - `src/hpdf_doc.c` (2.469 L) -> `src/doc.blood`
- `.h` (2.253 L):
  - `include/hpdf.h` (1.674 L) -> `lib.blood`
  - `include/hpdf_doc.h` (165 L) -> `src/doc.blood`
  - `include/hpdf_pages.h` (136 L) -> `src/pages.blood`
  - `include/hpdf_catalog.h` (93 L) -> `src/catalog.blood`
  - `include/hpdf_gstate.h` (83 L) -> `src/gstate.blood`
  - `include/hpdf_info.h` (51 L) -> `src/info.blood`
  - `include/hpdf_ext_gstate.h` (41 L) -> `src/ext_gstate.blood`
  - `include/hpdf_version.h` (10 L) -> `lib.blood`

Al terminar:

- El monitor debe mostrar `F2-Documento` al **100,00%** (`10886/10886`, `15/15 archivos`) **solo si realmente está portado y probado**.
- Las 15 filas de F2 deben quedar en `[x]` (o `[~]` con explicación exacta si algo queda a medias; ver regla de honestidad abajo).
- `python3 scripts/port_status.py --strict` debe terminar con código 0.
- `blood check`, `blood lint` y `blood test` deben pasar con código 0.
- Debe existir un test de **Hito 2** que genere y valide un PDF multipágina con gráficos vectoriales y metadatos `/Info`, sin usar módulos de F3–F6.

## Antes de tocar nada: leer y verificar

1. Lee completos `AGENTS.md`, `PLAN.md`, `PORT_PROGRESS.md` (incluida la sección **“Decisiones y limitaciones documentadas de F1”**), `PROMPT_FASE1.md` y los módulos Blood existentes en `src/` y `lib.blood`.
2. Localiza el binario de Blood: `command -v blood`; si no está en el `PATH` de tu shell, usa `$HOME/.blood/bin/blood`. Ejecuta `blood --version` y `blood guide`. Si no existe, **detente y repórtalo**; no inventes ni simules verificaciones.
3. Ejecuta:
   - `python3 scripts/port_status.py --phase F2` → debe mostrar el estado inicial `0/10886` y `(0/15 archivos)`.
   - `python3 scripts/port_status.py --strict` → debe salir con código 0.
   - `blood check && blood lint && blood test` → deben pasar (24 tests de F1) antes de empezar.
4. Revisa los fuentes upstream de F2 en `upstream/libharu/src/` e `include/` (solo lectura), y consulta la sintaxis/API real de Blood con `blood guide std`, `blood map --sig 'std.*<clave>*'` y `blood show --docs <símbolo>` cuando dudes. No adivines firmas.

## Estado de partida de F1 (importante)

- `src/error.blood`, `types.blood`, `consts.blood`, `utils.blood`, `streams.blood`, `objects.blood`, `xref.blood` ya existen y pasan sus tests.
- Decisiones de F1 que debes respetar y, si necesitas ampliarlas, documentar:
  - las referencias indirectas usan `ObjRef { id, gen }` explícito en lugar de `HPDF_Proxy`; la resolución se hace vía `Xref.get_entry_by_id`;
  - `PdfDict` no tiene todavía hooks `before_write_fn`/`write_fn`/`after_write_fn` ni `filterParams`/`DecodeParms` (en F1 se dejaron diferidos a F2/F4); si F2 los necesita, añádelos de forma idiomática en Blood, con tests, y actualiza las notas de las filas de F1 afectadas;
  - `PdfDict.write` escribe `Length` directo calculado y `/Filter` como array; mantén la compatibilidad con los tests y el Hito 1;
  - los streams de archivo se modelan con `MemStream.save_to_file`/`load_from_file` sobre `std.sys.Fs`; no hay streams callback ni cifrado (cifrado es F5);
  - `lib.blood` actualmente solo contiene un stub `greet`; en F2 debes convertirlo en la API pública principal (`include/hpdf.h` + `include/hpdf_version.h`), reemplazando/retirando el stub sin romper la convención del paquete.

## Reglas obligatorias (no negociables)

- **Cero dependencias externas:** `package.blood` debe conservar `deps: []`. No toques `package.blood`/`package.lock`.
- **No toques `upstream/libharu/`** (solo lectura). Fuente de verdad del porte.
- **No implementes F3, F4, F5 ni F6.** En particular, no implementes fuentes/texto (F3), imágenes (F4), anotaciones/outlines/cifrado/PDF-A/U3D (F5) ni CJK (F6). Si `include/hpdf.h`, `doc.blood` o `pages.blood` referencian tipos o funciones de esas fases, modela solo lo necesario para F2 y documenta el diferido; no crees módulos falsos ni stubs que simulen funcionalidad.
- **Portado directo y transparente** desde los `.c`/`.h` de libharu, idiomático para Blood, priorizando `std.bytes.Bytes`, slices `[u8]`, `Vec<T>`, tipos `Copy` cuando aplique y cero copias innecesarias. Nada de capas opacas innecesarias.
- **Reglas de sintaxis Blood (v0.0.28)**: `pub`/`priv` explícitos; **no uses `let mut`** (los locales son mutables hasta ser prestados; escribe `let`); sin `;` final; `//` y `///` para comentarios (no `/* */`); `fails { Error }` para errores; `Vec` está en el preludio; `loop`, `for i in 0..n`, `if x is .Some(v)`; `get_view`/`get_cloned` en lugar de `get`; `?` para propagar fallos; para valores esperados con error usa `try expr`/`catch`. Antes de escribir un helper reutilizable, compruébalo en `std` con `blood map --sig 'std.*<clave>*'`.
- **Honestidad de estado (crítica, aprendida de la auditoría de F1):**
  - No marques `[x]` sin pruebas reales de lo que se afirma.
  - Si algo queda parcial o diferido a otra fase, marca `[~]` o, si es una desviación deliberada permitida, deja `[x]` **solo si** la nota de la fila y la sección de limitaciones lo explican con precisión.
  - No dejes la sección de pendientes vacía si hay capacidades de la fase sin portar.
  - Actualiza `PORT_PROGRESS.md` tras cada módulo, con notas concretas por fila y una sección de decisiones/limitaciones de F2 al final.
- **No modifiques** `scripts/port_status.py`, `PLAN.md`, `AGENTS.md`, `PROMPT_FASE1.md` ni `upstream/` salvo que sea imprescindible; si detectas un error, repórtalo. No borres tests para “arreglar” fallos.

## Orden de trabajo recomendado para F2

Después de cada bloque ejecuta `blood check && blood lint && blood test` y actualiza `PORT_PROGRESS.md` (puedes usar `[~]` mientras trabajas y cambiar a `[x]` solo al pasar las pruebas).

### Bloque 1 — Catálogo, Info y Estado gráfico base

1. **`src/catalog.blood`** (`include/hpdf_catalog.h` + `src/hpdf_catalog.c`, 385+93 L):
   - Raíz `/Catalog` del PDF: `/Type /Catalog`, `/Pages`, `/Names`, `/Dests`, `/Outlines` (diferido F5), `/ExtGState`, `/ViewerPreferences`, `/PageMode`, `/PageLayout`, `/OpenAction`, `/AcroForm`, `/Threads`, `/StructTreeRoot`, `/OCProperties`, `/Metadata`, etc. según lo que implemente `hpdf_catalog.c`.
   - Porta la API pública/estructuras usadas por `doc.c`/`pages.c`; todo lo que dependa de anotaciones/outlines/etc. de F5 debe quedar claramente marcado como diferido, sin fingir implementación.
   - Tests de diccionario `/Catalog`, valores por defecto y escritura.

2. **`src/info.blood`** (`include/hpdf_info.h` + `src/hpdf_info.c`, 172+51 L):
   - Metadatos `/Info`: `CreationDate`, `ModDate`, `Author`, `Creator`, `Producer`, `Title`, `Subject`, `Keywords`, `Trapped`, `GTS_PDFX`.
   - Formateo de fechas PDF (`Date` de `types.blood`), valores por defecto y escritura como diccionario PDF.
   - Tests de fecha/hora, campos y serialización.

3. **`src/gstate.blood`** (`include/hpdf_gstate.h` + `src/hpdf_gstate.c`, 122+83 L):
   - Estado gráfico (`q`/`Q`), pila de estados (`save`/`restore`), límites (`LIMIT_MAX_GSTATE`), valores por defecto (`DEF_LINEWIDTH`, `DEF_LINECAP`, `DEF_LINEJOIN`, `DEF_MITERLIMIT`, `DEF_FLATNESS`, `DEF_HSCALING`, `DEF_WORDSPACE`, `DEF_CHARSPACE`, `DEF_LEADING`, `DEF_RENDERING_MODE`, `DEF_RISE`, etc.).
   - Operadores de estado gráfico que libharu emite desde `hpdf_gstate.c`.
   - Tests de apilado y valores.

4. **`src/ext_gstate.blood`** (`include/hpdf_ext_gstate.h` + `src/hpdf_ext_gstate.c`, 153+41 L):
   - Diccionario `/ExtGState` (`CA`, `ca`, `BM`, `SMask`, etc. según upstream), límites y validaciones existentes en `hpdf_ext_gstate.c`.
   - Tests de creación/escritura de extgstate.

### Bloque 2 — Páginas (`pages.blood`)

5. **`src/pages.blood`** (`include/hpdf_pages.h` + `src/hpdf_pages.c`, 2.402+136 L):
   - Árbol de páginas `/Pages` con `/Kids`, `/Count`, `/Parent`, `/MediaBox`, `/CropBox`, `/BleedBox`, `/TrimBox`, `/ArtBox`.
   - Creación/eliminación/inserción de páginas, numeración, atributos heredables, rotación, tamaños (`PageSize`/`PageDirection`, dimensiones de página de `hpdf_pages.c`), transiciones/visor si pertenecen a páginas.
   - Contenido de página (stream de contenido) y su asociación con `/Contents`; el stream puede comprimirse con Flate usando `streams.blood`.
   - Si `hpdf_pages.c` usa callbacks/hooks de `HPDF_Dict_Rec` (`before_write_fn`/`write_fn`/`after_write_fn`) o `HPDF_Page_Rec`, adapta el diseño a Blood de forma explícita (campos/estado y funciones de escritura) sin dependencias externas.
   - Tests de árbol multipágina, `/Count`, `/Kids`, `MediaBox` y escritura.

### Bloque 3 — Operadores de página (`page_ops.blood`)

6. **`src/page_ops.blood`** (`src/hpdf_page_operator.c`, 2.930 L):
   - Operadores gráficos y de texto de contenido PDF que libharu emite: `q`/`Q`, matrices `cm`, trazos (`m`, `l`, `c`, `v`, `y`, `h`, `re`, `S`, `s`, `f`, `f*`, `B`, `B*`, `b`, `b*`, `n`), estilos de línea (`w`, `J`, `j`, `M`, `d`, `ri`), colores (`g`, `G`, `rg`, `RG`, `k`, `K`, `cs`, `CS`, `sc`, `SC`, `scn`, `SCN`), estado gráfico, texto básico de operadores (`BT`, `ET`, `Tf`, `Td`, `TD`, `Tm`, `T*`, `TL`, `Tc`, `Tw`, `Tz`, `Tr`, `Ts`, `Tj`, `TJ`, `'`, `"`).
   - El texto/fuentes reales (métricas, codificaciones, embedding) son F3: implementa los operadores de contenido y la API de bajo nivel de F2 sin inventar fuentes Base14/encoder. Los helpers que dependan de `fontdef`/`encoder` deben quedar correctamente aislados/diferidos y documentados.
   - Implementa la validación de estado/modo gráfico (`GMODE_*`) y límites de operandos de libharu.
   - Tests de generación de content streams para formas, colores, trazos y operadores de texto básicos.

### Bloque 4 — Documento (`doc.blood`)

7. **`src/doc.blood`** (`include/hpdf_doc.h` + `src/hpdf_doc.c`, 2.469+165 L):
   - API principal `Document` (equivalente a `HPDF_Doc`): creación/liberación/ownership, estado del documento, versión, error state, catálogo, info, páginas, gstate/extgstate, escritura final (`SaveToFile`, `SaveToStream` o equivalente), trailer y `xref` usando `xref.blood` y `streams.blood`.
   - Integra `catalog.blood`, `info.blood`, `pages.blood`, `page_ops.blood`, `gstate.blood`, `ext_gstate.blood`.
   - Funciones que dependen de F3 (fuentes), F4 (imágenes), F5 (anotaciones, outlines, cifrado, PDF/A, U3D, nombres, etc.): no implementes esas fases; deja la superficie mínima necesaria y documenta exactamente lo diferido en `PORT_PROGRESS.md`.
   - Tests de creación de documento, guardado en `MemFs`/stream y nueva carga estructural.

### Bloque 5 — API pública y versión (`lib.blood`)

8. **`lib.blood` + `include/hpdf.h` / `include/hpdf_version.h`** (1.674+10 L):
   - Convierte `lib.blood` en la API pública principal del paquete (reemplazando el stub `greet` y actualizando su test si aplica).
   - Expón los tipos, constantes y funciones públicas de F2 (Document, Page, Catalog, Info, GState, ExtGState, operadores de página) siguiendo `include/hpdf.h`; `hpdf_version.h` -> constantes de versión.
   - Las declaraciones de la API pública de F3–F5 pueden quedar planificadas/omitidas de forma explícita hasta que existan sus módulos; no declares funciones fantasma ni stubs falsos. Documenta el criterio en `PORT_PROGRESS.md`.
   - Añade tests de importación/uso desde la API pública.

### Bloque 6 — Hito 2: PDF multipágina con gráficos vectoriales y metadatos

9. Añade un test (en módulos de F2 o en un archivo de tests del paquete, sin crear módulos de F3–F6) que construya con la API de F2 un **PDF válido de al menos 2 páginas**, con:
   - objetos `/Catalog`, `/Pages` con `/Kids`/`/Count`, páginas `/Page` con `/MediaBox`, `/Parent` y `/Contents`;
   - al menos un content stream con gráficos vectoriales (por ejemplo rectángulo/líneas/curva y colores);
   - diccionario `/Info` con metadatos (título/autor/fecha);
   - `xref` correcta, `trailer` con `/Root` y `/Size`, `startxref` apuntando a la posición real de `xref` y terminación `%%EOF`.
   - El test debe validar estructuralmente los bytes generados. **Idealmente** valida también con herramienta externa disponible; en este entorno suelen estar `pdfinfo` y `gs` (Ghostscript): ejecútalos si están disponibles y registra el resultado en el informe. Si no hay herramientas, dilo explícitamente.
   - Guarda el PDF de prueba temporalmente si lo necesitas (por ejemplo con `provide { std.sys.Host }` y `std.sys.Fs`), pero no dejes archivos temporales en el repositorio al terminar.

## Verificación final (obligatoria, en este orden)

Ejecuta y conserva la salida literal de:

1. `python3 scripts/port_status.py --strict` → código 0, sin advertencias de desfase.
2. `python3 scripts/port_status.py --phase F2` → `100.00% | Portado: 10886/10886 | (15/15 archivos)` (o el estado honesto con `[~]` si queda algo diferido y explicado).
3. `blood check`
4. `blood lint` → `0 lint findings`.
5. `blood test` → código 0; ejecuta con `BLOOD_NO_VERDICT_CACHE=1` para confirmar que los tests realmente se ejecutan y pasan (no solo caché).

## Informe final para auditoría

Al terminar entrega un informe breve y verificable con:

1. Archivos Blood creados/modificados y qué fuentes de libharu porta cada uno.
2. Filas de `PORT_PROGRESS.md` cambiadas y estado final de cada una, con notas de lo diferido si aplica.
3. Salida literal (o resumen fiel) de los 5 comandos de verificación con su código de salida y el número de tests ejecutados/pasados.
4. Resultado del Hito 2 y validación externa (`pdfinfo`/`gs`) si se ejecutó.
5. Decisiones de diseño, desviaciones respecto a libharu y limitaciones encontradas.
6. Cualquier pendiente o bloqueo, indicando el error exacto y por qué no se marcó `[x]`.
