# Informe de rendimiento: `bpdf` (Blood) vs `libharu` (C)

**Meta del proyecto:** que `bpdf`, portado a Blood puro y sin dependencias externas (`deps: []`), **iguale o supere a `libharu` en todos los benchmarks de generación de PDF**, tanto con compresión como sin ella, manteniendo PDFs válidos y equivalencia funcional con upstream.

**Fecha de la línea base:** 2026-12-31
**Hardware:** Intel(R) Core(TM) i5-10505 @ 3.20 GHz, 12 hilos lógicos, Linux
**Blood:** `0.0.28` (`#de7e0ab5`)
**libharu:** `2.4.6` (fuente en `upstream/libharu/`)

---

## 1. Resumen ejecutivo

Se construyó un benchmark reproducible que compila dos ejecutables que generan exactamente el mismo contenido PDF:

- `libharu_bench`: C + `upstream/libharu`, compilado con `-O3 -DNDEBUG`.
- `bpdf_bench`: Blood + `bpdf`, compilado con `blood build --release --opt 3`.

Los ejecutables viven en `/tmp/opencode/bpdf-bench/` y el código fuente y scripts quedan versionados en el proyecto, dentro de `bench/`.

Estado actual de la línea base (mediana de 7 ejecuciones intercaladas; cada ejecución genera 3 documentos de 100 páginas):

| Modo | Compresión | libharu C | bpdf Blood | libharu / Blood | Estado |
|---|---:|---:|---:|---:|---|
| CJK (JP/KR/CNS/CNT) | No | 25,58 ms | 118,42 ms | 0,22x | **Por optimizar (~4,6x más lento)** |
| CJK (JP/KR/CNS/CNT) | Sí | 30,50 ms | 120,16 ms | 0,25x | **Por optimizar (~4,0x más lento)** |
| Latín (Base14) | No | 7,75 ms | 10,97 ms | 0,71x | **Por optimizar (~1,4x más lento)** |
| Latín (Base14) | Sí | 21,40 ms | 17,11 ms | 1,25x | Ya gana |
| Imágenes (PNG/JPEG/raw) | No | 3,24 ms | 2,82 ms | 1,15x | Ya gana |
| Imágenes (PNG/JPEG/raw) | Sí | 14,03 ms | 4,11 ms | 3,41x | Ya gana |
| Fuentes TTF + Type1 | No | 9,31 ms | 104,87 ms | 0,09x | **Por optimizar (~11,3x más lento)** |
| Fuentes TTF + Type1 | Sí | 23,17 ms | 108,59 ms | 0,21x | **Por optimizar (~4,8x más lento)** |
| Extras F5 | No | 4,36 ms | 4,18 ms | 1,04x | Ya gana |
| Extras F5 | Sí | 14,71 ms | 5,38 ms | 2,74x | Ya gana |
| Cifrado RC4 R3 | No | 11,48 ms | 14,27 ms | 0,80x | **Por optimizar (~1,25x más lento)** |
| Cifrado RC4 R3 | Sí | 23,53 ms | 17,40 ms | 1,35x | Ya gana |

Lectura rápida:

- **Imágenes, Extras F5 y compresión ya ganan**: el decodificador PNG nativo y, sobre todo, el deflate de Blood rinden por encima de libpng/zlib en estas cargas.
- **Cifrado** está cerca de la paridad: pierde sin compresión y gana con compresión.
- **CJK y fuentes incrustadas** son los grandes cuellos de botella actuales. La causa dominante no es el coste de Blood como lenguaje, sino **copias y bookkeeping del port en rutas calientes por página** (clonación de encoders/fontdefs y registro lineal de glifos usados).

---

## 2. Metodología y reproducibilidad

### 2.1 Compilación

```bash
cd /mnt/datos-ntfs/Proyectos/bpdf
bash bench/build_bench.sh /tmp/opencode/bpdf-bench
```

El script:

1. Configura y compila `upstream/libharu` en `/tmp/opencode/bpdf-bench/lh-build` con `CMAKE_BUILD_TYPE=Release` (`-O3 -DNDEBUG`).
2. Compila `bench/libharu_bench.c` con `gcc -O3 -DNDEBUG` y lo enlaza contra libhpdf/libz/libpng/libm.
3. Copia el paquete `bpdf` a una carpeta temporal de staging (`/tmp/opencode/bpdf-bench/stage`) y añade `bench/bpdf_bench_main.blood.in` como entry.
4. Compila el ejecutable Blood con `blood build bpdf.main --release --opt 3`.

Los binarios quedan en:

- `/tmp/opencode/bpdf-bench/libharu_bench`
- `/tmp/opencode/bpdf-bench/bpdf_bench`

### 2.2 Ejecución individual

```bash
cd /mnt/datos-ntfs/Proyectos/bpdf
# Uso: <salida.pdf> <paginas> <reps> <compress 0|1> <mode>
# mode: cjk | latin | images | fonts | extras | encrypt

/tmp/opencode/bpdf-bench/libharu_bench /tmp/out_c.pdf 100 1 0 cjk
/tmp/opencode/bpdf-bench/bpdf_bench    /tmp/out_b.pdf 100 1 0 cjk

/tmp/opencode/bpdf-bench/libharu_bench /tmp/out_c.pdf 100 1 1 images
/tmp/opencode/bpdf-bench/bpdf_bench    /tmp/out_b.pdf 100 1 1 images
```

Hay que ejecutar desde la raíz del proyecto cuando el modo use assets relativos (`images`, `fonts`).

### 2.3 Comparación intercalada

```bash
python3 bench/run_compare.py /tmp/opencode/bpdf-bench 100 3 7
# Solo algunos modos:
python3 bench/run_compare.py /tmp/opencode/bpdf-bench 100 3 7 images,fonts,extras,encrypt
```

Argumentos: `dir_ejecutables paginas reps_por_proceso runs_por_implementacion [modos]`.

`run_compare.py` aleatoriza el orden de las implementaciones en cada ronda, ejecuta ambos binarios con la misma configuración y publica mediana, mínimo, máximo, tamaño de PDF y ratio `libharu / Blood`.

### 2.4 Cargas de trabajo

| Modo | Qué genera por documento |
|---|---|
| `cjk` | Páginas con cabecera Helvetica-Bold, 4 bloques de texto JP/KR/CNS/CNT en fuentes predefinidas CID (`MS-Mincho`+`90ms-RKSJ-H`, `Batang`+`KSCms-UHC-H`, `SimSun`+`GBK-EUC-H`, `MingLiU`+`ETen-B5-H`) y una línea vertical JP con `90ms-RKSJ-V`. |
| `latin` | 40 líneas/página alternando Helvetica, Times-Roman y Courier en WinAnsiEncoding. |
| `images` | Carga 5 PNG (`basn2c08`, `basn6a08`, `basn3p04`, `basn2c16`, `basn0g08`), 2 JPEG (`rgb.jpg`, `gray.jpg`) y 2 raw (`32_32_rgb.dat`, `32_32_gray.dat`); dibuja las 9 imágenes en cada página. |
| `fonts` | Incrusta `PenguinAttack.ttf` y Type1 `a010013l.afm/.pfb`; dibuja 30 líneas/página alternando TTF y Type1. |
| `extras` | Por página: rectángulo relleno, shading Type-4, destino, outline hijo, anotación URI y anotación Text; más `PageLabels` y `OpenAction`. |
| `encrypt` | Igual que `latin` pero con RC4 R3 128 bits (`owner_bench` / `user_bench`) y permisos `READ|PRINT`. |

### 2.5 Validación de los PDFs generados

```bash
gs -q -dNOPAUSE -dBATCH -sDEVICE=nullpage /tmp/opencode/bpdf-bench/bench_blood_cjk_1.pdf
gs -q -dNOPAUSE -dBATCH -sDEVICE=nullpage -sPDFPassword=user_bench \
   /tmp/opencode/bpdf-bench/bench_blood_encrypt_1.pdf
pdfinfo /tmp/opencode/bpdf-bench/bench_blood_images_0.pdf
```

Los PDFs de todos los modos pasan Ghostscript (`gs`, exit 0; el cifrado con su contraseña) y `pdfinfo` (páginas, tamaño, título y versión correctos). El contenido de texto/CJK extraído con `pdftotext` coincide entre ambos motores.

---

## 3. Diagnóstico de cuellos de botella

### 3.1 CJK: clonación de encoders por página

Síntomas medidos:

- 1 página: `0,82 ms/doc` Blood vs `1,00 ms/doc` C (Blood ya gana en arranque).
- 10 páginas: `2,37x` más lento.
- 100 páginas: `4,66x` más lento.
- 300 páginas: `6,97x` más lento.

El coste extra crece linealmente con las páginas (~0,45–0,5 ms/página). En `src/pages.blood`, `Page.register_page_font` guarda una copia `font.clone_lightweight()` por fuente y por página. En `src/font.blood`, `Font.clone_lightweight` clona `fontdef.clone_lightweight()` y `encoder.clone()`. Para CJK, `Encoder.clone()` copia `CMapEncoderAttr`, que incluye:

- `unicode_map: Vec<u16>` de 65.536 entradas (~128 KB)
- `cid_map: Vec<u16>` de 65.536 entradas (~128 KB)
- más rangos CMap/code space/notdef/JWW

Con 5 fuentes CJK por página son ~1,3 MB copiados por página; 100 páginas suponen ~130 MB de copias. En C el `Page`/`Font`/`Encoder` son punteros compartidos y no se copia ningún mapa.

Puntos concretos a atacar:

- `src/pages.blood`: `Page.register_page_font`, `Page.page_fonts` y su uso en `page_ops.blood`.
- `src/font.blood`: `Font.clone_lightweight`.
- `src/doc.blood`: `Document.get_font` (también clona el encoder completo al crear cada `Font`), `Document.fonts`/`font_def_indices`/`encoders`.
- `src/font_cid.blood`: `type0_font_text_width`, `type0_font_measure_text`, `Font.type0_write_to_xref` (deben operar sobre referencias compartidas, no sobre copias).

### 3.2 Fuentes TTF/Type1: clone por página + registro lineal de glifos

Síntomas:

- Con 100 páginas: `11,3x` más lento sin compresión y `4,8x` más lento con compresión.
- El coste se dispara con las páginas y el texto dibujado.

Causas principales:

1. `FontDef.clone_lightweight` copia `Type1FontDefAttr.widths` y `TTFontDefAttr.h_metric` por página al registrar la fuente.
2. `Page.record_rendered_bytes` (en `src/pages.blood`) llama a `Page.record_used_code` por cada carácter; `record_used_code` hace una **búsqueda lineal** sobre `used_font_codes`, creando un coste O(n²) por página con muchas líneas. Además `internal_write_text_bytes` lo invoca en cada `Tj`.
3. `sync_used_font_codes` en `src/doc.blood` recorre todos los códigos usados al serializar y marca glifos Unicode con `tt_mark_unicode_used`.
4. El subsetting TTF (`tt_save_font_data`, reconstrucción `glyf`/`loca`/`hmtx`) se paga íntegro cada vez que se guarda el documento; es esperable, pero debe medirse con el mismo criterio que libharu y sin clones extra.

Puntos concretos:

- Sustituir `used_font_codes: Vec<UsedFontCode>` + búsqueda lineal por una estructura O(1) por fuente (bitset de 256/65536 bits o `[bool; ...]`/`std.bytes.ByteSet`), conservando el orden de emisión cuando haga falta.
- Eliminar copias de `FontDef`/`Font` por página mediante referencias e índices al documento.
- Revisar `tt_mark_unicode_used`/`tt_mark_code_used` para marcar por lote al final de la página en vez de carácter a carácter.

### 3.3 Latín: overhead de página/fuente y escritura de texto

Síntomas: `1,4x` más lento sin compresión; ya gana con compresión.

Causas probables:

- `Page.register_page_font` vuelve a copiar `Type1FontDefAttr.widths` (256 `CharData`) y `PdfDict`/`fontdef` por página y por fuente.
- Construcción de cadenas temporales y formateo de números reales (`write_real`) en cada operador de texto.
- `Page.record_rendered_bytes` también se ejecuta para fuentes TrueType/Base14 aunque no haya subsetting pendiente.

Acciones: compartir fuentes por referencia, evitar clonar `widths` si no va a mutarse y optimizar `write_real`/formato de texto en `src/page_ops.blood`/`src/streams.blood`.

### 3.4 Imágenes

Rendimiento actual: **1,15x** (sin compresión) y **3,41x** (con compresión) a favor de Blood.

Fortalezas a preservar:

- Decodificador PNG Blut puro (`src/image_png.blood`) compite con libpng en los fixtures de 32×32.
- JPEG passthrough y raw son rápidos.
- El deflate de Blood comprime más rápido y deja PDFs más pequeños que zlib en esta carga.

Riesgo: la carga `images` usa imágenes pequeñas; añadir en el futuro un test con PNGs grandes (p. ej. fotos 512×512/1024×1024) para confirmar que la ventaja se mantiene en decodificación intensiva.

### 3.5 Extras F5

Rendimiento actual: **1,04x** sin compresión y **2,74x** con compresión. La lógica de anotaciones, outlines, destinos, PageLabels y shading ya está en paridad o por delante. Mantener la regresión con el runner para que futuras optimizaciones no la rompan.

### 3.6 Cifrado RC4 R3

Rendimiento actual: **0,80x** sin compresión (`14,27 ms` vs `11,48 ms`) y **1,35x** con compresión. El sobrecoste sin compresión está en MD5/RC4 y en la copia/streaming de los streams cifrados (`src/encrypt.blood`, `src/xref.blood`, `src/streams.blood`).

Acciones: evitar asignaciones temporales por stream, y reutilizar buffers en `Md5Ctx`/`Arc4Ctx`; el objetivo es superar a libharu también sin compresión.

---

## 4. Objetivos de aceptación: ganar en todo

Criterio de "ganar en todo" para el cierre de la optimización:

1. Para **todos** los modos (`cjk`, `latin`, `images`, `fonts`, `extras`, `encrypt`) y **ambos** valores de compresión (`0` y `1`), el ratio `libharu / Blood` debe ser **> 1,0** en el benchmark de 100 páginas × 3 reps × 7 runs.
2. En el escalado de CJK y fuentes, la pendiente por página de Blood debe ser menor o igual que la de libharu (no solo ganar por arranque).
3. Los 12 casos deben seguir generando PDFs válidos (Ghostscript exit 0, `pdfinfo` correcto, texto extraíble).
4. Mantener `python3 scripts/port_status.py --strict` en 100% y `blood check`, `blood lint` y `blood test` en verde (99+ tests; añadir tests de rendimiento/regresión si aplica).
5. `package.blood` debe seguir con `deps: []`, sin tocar `upstream/libharu/` y sin dependencias externas.

Tabla de metas mínimas sugeridas:

| Modo | Compresión | Ratio actual | Meta mínima |
|---|---:|---:|---:|
| CJK | No | 0,22x | ≥ 1,00x (ideal ≥ 1,20x) |
| CJK | Sí | 0,25x | ≥ 1,00x (ideal ≥ 1,20x) |
| Latín | No | 0,71x | ≥ 1,05x |
| Latín | Sí | 1,25x | mantener ≥ 1,15x |
| Imágenes | No | 1,15x | mantener ≥ 1,10x |
| Imágenes | Sí | 3,41x | mantener ≥ 2,50x |
| Fuentes | No | 0,09x | ≥ 1,00x |
| Fuentes | Sí | 0,21x | ≥ 1,00x |
| Extras | No | 1,04x | mantener ≥ 1,05x |
| Extras | Sí | 2,74x | mantener ≥ 2,00x |
| Cifrado | No | 0,80x | ≥ 1,00x |
| Cifrado | Sí | 1,35x | mantener ≥ 1,15x |

---

## 5. Plan de optimización priorizado

### O1 — Eliminar clones en caliente de fuentes y encoders (mayor impacto)

Objetivo: quitar la raíz del coste de CJK y fuentes.

- Cambiar `Page.page_fonts` para que guarde referencias ligeras compartidas (índice al `Document.fonts`/`fontdefs`/`encoders`, o un handle con datos inmutables compartidos) en lugar de `Font.clone_lightweight()` con `CMapEncoderAttr` completo.
- Hacer que `Document.get_font` y `Page.register_page_font` no clonen `Vec` de 65.536 entradas; compartir mapas de encoder entre fuentes que usan el mismo encoding.
- Medir ya con `bench/run_compare.py` modo `cjk` y `fonts`: el objetivo de O1 es pasar CJK de ~4–5x a menos de 1,5x y reducir fuentes drásticamente.

### O2 — Bookkeeping de glifos O(1) para TTF/TrueType

Objetivo: eliminar el O(n²) de `record_used_code` y el coste de subsetting redundante.

- Reemplazar la búsqueda lineal de `Page.used_font_codes` por marcas O(1) por `font_ref` (bitset/byte set) y materializar el vector final al sincronizar.
- Marcar glifos al cerrar texto/página o al serializar, no por carácter en cada `Tj`.
- Evitar `record_rendered_bytes` para fuentes que no lo necesitan (`Type1`/Base14).
- Objetivo: modo `fonts` ≥ 1,0x en ambos modos de compresión y sin pérdida de subconjuntos TTF.

### O3 — Compartir `FontDef` y optimizar operadores de texto

Objetivo: modo `latin` sin compresión ≥ 1,05x y mejorar CJK.

- Evitar copiar `Type1FontDefAttr.widths`/`TTFontDefAttr` en cada página.
- Optimizar `Page.text_width`, `show_text`, `text_out` (`src/page_ops.blood`) para evitar formateos/alocaciones temporales por operador.
- Reducir copias en `PdfDict`/`Font` ligeros y en `MemStream` de página.

### O4 — Cifrado y streams

Objetivo: `encrypt` sin compresión ≥ 1,0x.

- Reutilizar buffers en MD5/RC4 y evitar copias completas de streams al cifrar (`src/encrypt.blood`, `src/xref.blood`, `src/streams.blood`).
- Mantener la ventaja de deflate en los modos comprimidos.

### O5 — Endurecer el benchmark y añadir cargas representativas

- Añadir a `run_compare.py`/bench una verificación automática de ratio mínima por modo.
- Añadir escenarios de imágenes más grandes (PNG RGBA/RGB de mayor tamaño) y documentos con más fuentes/encoders simultáneos.
- Añadir test de escalado (`pages=1,10,100,300`) en el informe final de cierre.

---

## 6. Comandos de verificación tras cada optimización

```bash
cd /mnt/datos-ntfs/Proyectos/bpdf

# Regenerar ejecutables tras cambios en bpdf
bash bench/build_bench.sh /tmp/opencode/bpdf-bench

# Benchmark completo (12 casos, 100 páginas x 3 reps x 7 runs)
python3 bench/run_compare.py /tmp/opencode/bpdf-bench 100 3 7

# Verificación funcional
python3 scripts/port_status.py --strict
blood check
blood lint
BLOOD_NO_VERDICT_CACHE=1 blood test
```

---

## 7. Estado de archivos

- `bench/libharu_bench.c`: benchmark C contra libharu.
- `bench/bpdf_bench_main.blood.in`: benchmark Blood contra bpdf (se copia a un staging temporal al compilar).
- `bench/build_bench.sh`: compila libharu Release y bpdf Blood `--release --opt 3` en `/tmp/opencode/bpdf-bench`.
- `bench/run_compare.py`: runner intercalado con mediana/mín/máx, tamaños y ratios.
- `bench/README.md`: uso de los ejecutables y modos.
- `INFORME.md`: este informe.
- `AGENTS.md` y `PORT_PROGRESS.md`: se conservan porque contienen las reglas del proyecto y el inventario que consume `scripts/port_status.py`. Los antiguos `PLAN.md` y `PROMPT_FASE1.md`..`PROMPT_FASE6.md` fueron eliminados.
