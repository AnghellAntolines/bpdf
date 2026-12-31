# Prompt de ejecución — Fase 1 (`F1-Núcleo`) de `bpdf`

Trabajas en `/mnt/datos-ntfs/Proyectos/bpdf`, un paquete Blood puro que porta `upstream/libharu` a Blood sin dependencias externas.

## Objetivo único

Completar **solo la Fase 1 (`F1-Núcleo`)** del plan: **7.476 líneas** repartidas en **26 filas** de `PORT_PROGRESS.md` (17 `.c` + 9 `.h`). Al terminar:

- El monitor debe mostrar `F1-Núcleo` al **100,00%** (`7476/7476`, `26/26 archivos`).
- Los 26 archivos de F1 deben quedar en `[x]` o `[-]` según se indica abajo.
- `python3 scripts/port_status.py --strict` debe terminar con código 0.
- `blood check`, `blood lint` y `blood test` deben pasar.

## Antes de tocar nada: leer y verificar

1. Lee completos `AGENTS.md`, `PLAN.md` y `PORT_PROGRESS.md`.
2. Ejecuta `blood --version` y `blood guide`. Si `blood` no existe en el `PATH`, **detente y repórtalo**; no inventes ni simules verificaciones.
3. Ejecuta `python3 scripts/port_status.py --phase F1` y confirma el estado inicial: `0/7476` y `(0/26 archivos)`. Ejecuta también `python3 scripts/port_status.py --strict`; debe salir con código 0.
4. Antes de programar, consulta la sintaxis y utilidades reales con `blood guide std`, `blood map --sig 'std.*<palabra>*'` y `blood show --docs <símbolo>` cuando tengas dudas (por ejemplo `std.compress.*`, `std.bytes.*`, `std.sys.Fs`, `std.text.*`). No adivines firmas.

## Reglas obligatorias (no negociables)

- **Cero dependencias externas:** `package.blood` debe conservar `deps: []`. No agregues paquetes ni toques `package.blood`/`package.lock`.
- **No toques `upstream/libharu/`** (solo lectura). Fuente de verdad del porte.
- **No implementes nada de F2, F3, F4, F5 ni F6.** En particular, no crees `catalog.blood`, `pages.blood`, `doc.blood`, `lib.blood` ni fuentes/imágenes.
- **Portado directo y transparente** desde los `.c`/`.h` de libharu, idiomático para Blood, priorizando `std.bytes.Bytes`, slices `[u8]`, `Vec<T>`, tipos `@derive(Copy)` cuando aplique y cero copias innecesarias.
- Reglas de sintaxis Blood (skill v0.0.28): `pub`/`priv` explícitos; `let` inmutable por defecto; sin `;` final; `//` y `///` para comentarios (no `/* */`); `fails { Error }` para errores; `Vec` está en el preludio; `loop`, `for i in 0..n`, `if x is .Some(v)`; `get_view`/`get_cloned` en lugar de `get`; `?` para propagar fallos. Antes de escribir un helper reutilizable, comprueba en `std` con `blood map --sig 'std.*<clave>*'`.
- **No marques `[x]` sin pruebas reales.** Si algo queda a medias, deja `[~]` y explica exactamente qué falta y el error literal.
- Si un comando falla, corrige el código y repite. No borres archivos de `upstream/` ni tests para “arreglar” fallos.

## Orden de trabajo de la Fase 1

Haz las partes en este orden. Tras cada bloque, ejecuta `blood check && blood lint && blood test` y actualiza `PORT_PROGRESS.md` (puedes usar `[~]` mientras trabajas y cambiar a `[x]` solo al pasar las pruebas).

### Paso 1 — Higiene: `mmgr` y `list` (marcar `[-]`)

Lee `upstream/libharu/src/hpdf_mmgr.c`, `src/hpdf_list.c`, `include/hpdf_mmgr.h` y `include/hpdf_list.h`. Confirma que su función (gestión de memoria y listas enlazadas) queda cubierta por ownership/`Vec<T>` de Blood. No generes código para ellos.

En `PORT_PROGRESS.md`, cambia a `[-]` estas 4 filas (conserva sus destinos `N/A`):

- `src/hpdf_mmgr.c`
- `include/hpdf_mmgr.h`
- `src/hpdf_list.c`
- `include/hpdf_list.h`

### Paso 2 — `src/error.blood` (118 + 219 L)

Porta `src/hpdf_error.c` + `include/hpdf_error.h` a `src/error.blood`: `enum Error` idiomático con `fails { Error }`, conservando los códigos y significados de libharu (como mínimo los usados por F1, idealmente todos: memoria, E/S, stream, etc.). Incluye tests.

Marca `[x]`: `src/hpdf_error.c` y `include/hpdf_error.h`.

### Paso 3 — `src/types.blood` y `src/consts.blood` (635 + 549 + 86 L)

- `include/hpdf_types.h` -> `src/types.blood`: `Point`, `Rect`, `RgbColor`, `CmykColor`, `PageSize`, `PageDirection`, `LineCap`, `LineJoin` y demás tipos básicos de libharu. Tipos `Copy` cuando corresponda.
- `include/hpdf_consts.h` + `include/hpdf_conf.h` -> `src/consts.blood`: versiones, límites, tamaños de página, constantes de compresión/streams/modo de error, etc.

Marca `[x]`: `include/hpdf_types.h`, `include/hpdf_consts.h`, `include/hpdf_conf.h`.

### Paso 4 — `src/utils.blood` (453 + 165 L)

Porta `src/hpdf_utils.c` + `include/hpdf_utils.h` a `src/utils.blood`: conversión rápida de enteros y flotantes a texto PDF, manipulación de strings/bytes y helpers que use el resto de F1. Escribe el número PDF directamente en `std.bytes.Bytes` sin copias innecesarias. Añade tests para casos límite (cero, negativos, decimales, valores grandes, etc.).

Marca `[x]`: `src/hpdf_utils.c`, `include/hpdf_utils.h`.

### Paso 5 — `src/streams.blood` (1.466 + 280 L)

Porta `src/hpdf_streams.c` + `include/hpdf_streams.h` a `src/streams.blood` sobre `std.bytes.Bytes`. Implementa lectores/escritores de memoria y archivo que aplica libharu, y la compresión deflate usando `std.compress.deflate` (consulta su firma exacta con `blood map --sig 'std.compress.*'`). Si Blood no ofrece alguna capacidad necesaria (p. ej. archivo real), modela la parte de memoria y documenta la limitación; no añadas dependencias. Incluye tests de ida y vuelta (comprimir/descomprimir o memoria/archivo según aplique).

Marca `[x]`: `src/hpdf_streams.c`, `include/hpdf_streams.h`.

### Paso 6 — `src/objects.blood` (1.749 + 644 L)

Porta a `src/objects.blood` todo el modelo de objetos PDF desde:

- `src/hpdf_objects.c`
- `src/hpdf_null.c`
- `src/hpdf_boolean.c`
- `src/hpdf_number.c`
- `src/hpdf_real.c`
- `src/hpdf_name.c`
- `src/hpdf_string.c`
- `src/hpdf_binary.c`
- `src/hpdf_direct.c`
- `src/hpdf_array.c`
- `src/hpdf_dict.c`
- `include/hpdf_objects.h`

Cada objeto debe poder escribirse serializado como PDF (literal/hex, diccionarios, arrays, referencias indirectas, etc.) y resolverse según la semántica de libharu. Añade tests de serialización y casos borde.

Marca `[x]` las 11 filas `.c` y la fila `include/hpdf_objects.h`.

### Paso 7 — `src/xref.blood` (356 L)

Porta `src/hpdf_xref.c` a `src/xref.blood`: numeración de objetos indirectos, registro de posiciones/offsets, tabla `xref` y `trailer` con `/Size`, `/Root`, etc. Incluye tests.

Marca `[x]`: `src/hpdf_xref.c`.

### Paso 8 — Hito 1: PDF mínimo válido

En un `blood test` (dentro de los módulos de F1 o en un archivo de tests del paquete, sin crear módulos de F2), construye con los diccionarios genéricos de `objects.blood` + `xref.blood` + `streams.blood` un **PDF mínimo válido con una página en blanco**: objetos `/Catalog`, `/Pages`, `/Page` con `/MediaBox`, sin necesitar `catalog.blood`/`pages.blood`/`doc.blood`.

El test debe verificar sobre los bytes generados:

- Cabecera que empiece por `%PDF-`.
- Al menos una tabla `xref`, una entrada `trailer` con `/Root`, `startxref` y que el archivo termine en `%%EOF`.
- Que el offset de `startxref` apunte a la posición real de `xref`.
- Idealmente, comprobar con una herramienta externa disponible (p. ej. `qpdf --check` o `pdfinfo` si están instaladas); si no hay herramientas, valida estructuralmente en el test y dilo en el informe.

## Estados finales esperados en `PORT_PROGRESS.md`

Debes actualizar exactamente estas 26 filas de F1:

- `[-]` (4): `src/hpdf_mmgr.c`, `include/hpdf_mmgr.h`, `src/hpdf_list.c`, `include/hpdf_list.h`.
- `[x]` (22): `src/hpdf_error.c`, `include/hpdf_error.h`, `include/hpdf_types.h`, `include/hpdf_consts.h`, `include/hpdf_conf.h`, `src/hpdf_utils.c`, `include/hpdf_utils.h`, `src/hpdf_streams.c`, `include/hpdf_streams.h`, `src/hpdf_objects.c`, `src/hpdf_null.c`, `src/hpdf_boolean.c`, `src/hpdf_number.c`, `src/hpdf_real.c`, `src/hpdf_name.c`, `src/hpdf_string.c`, `src/hpdf_binary.c`, `src/hpdf_direct.c`, `src/hpdf_array.c`, `src/hpdf_dict.c`, `include/hpdf_objects.h`, `src/hpdf_xref.c`.

No cambies el estado de archivos de otras fases.

## Verificación final (obligatoria, en este orden)

Ejecuta y conserva la salida literal de:

1. `python3 scripts/port_status.py --strict` → código 0, sin advertencias de desfase.
2. `python3 scripts/port_status.py --phase F1` → `100.00% | Portado: 7476/7476 | (26/26 archivos)`.
3. `blood check`
4. `blood lint`
5. `blood test` (si sale con código 2 porque no coincide ningún test, corrige los tests hasta que al menos uno se ejecute y pase).

No modifiques `scripts/port_status.py`, `PLAN.md`, `AGENTS.md` ni `upstream/` salvo que sea imprescindible; si crees que hay un error en ellos, repórtalo en vez de cambiarlo.

## Informe final para auditoría

Al terminar, entrega un informe breve con:

1. Archivos Blood creados y qué fuente de libharu porta cada uno.
2. Filas de `PORT_PROGRESS.md` cambiadas a `[x]` y `[-]`.
3. Salida literal (o resumen fiel) de los 5 comandos de verificación con su código de salida.
4. Decisiones de diseño o desviaciones respecto a libharu y limitaciones encontradas.
5. Cualquier pendiente o bloqueo, indicando el error exacto y por qué no se marcó `[x]`.
