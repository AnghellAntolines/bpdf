# Guía de colaboración (`bpdf`)

¡Gracias por tu interés en contribuir a `bpdf`! Esta guía explica cómo preparar el entorno, cómo está organizado el proyecto y qué convenciones seguimos para mantener el código limpio, rápido y fácil de mantener.

---

## 1. Preparar el entorno

### Requisitos

- **Obligatorios para compilar y usar el paquete:**
  - Toolchain de [Blood](https://github.com/anomalyco/blood) (`v0.0.30` o compatible).
  - **Clang 16+** (requerido por Blood para compilar ejecutables nativos).
- **Necesarios para ejecutar toda la suite de pruebas y benchmarks:**
  - `git` (para descargar los archivos de muestra y referencia en `upstream/libharu`).
  - Opcionales pero recomendados para validación PDF en pruebas de integración: `gs` (Ghostscript), `pdfinfo`, `pdftotext` y `pdftoppm`.
  - Opcional, solo para compilar el binario C de referencia en el benchmark (`bench/`): `cmake` y `gcc` (`bpdf` es 100 % Blood puro y no usa bibliotecas C).

### Clonar y ejecutar las pruebas

```bash
git clone https://github.com/AnghellAntolines/bpdf.git
cd bpdf

# Descarga libharu v2.4.6 en upstream/libharu (necesario para los recursos de
# prueba en demo/ y para compilar el benchmark en C; ignorado por git)
bash scripts/setup_upstream.sh

# Comprobación de tipos/propiedad, linter y pruebas unitarias + integración
blood check
blood lint
blood test
```

> **Nota:** Los usuarios que solo añaden `bpdf` como dependencia en su proyecto **no** necesitan `upstream/libharu`. Solo lo requieren las pruebas del repositorio (imágenes/fuentes/ICC de prueba en `demo/`) y el benchmark comparativo en `bench/`.

---

## 2. Principios de diseño del repositorio

1. **Cero dependencias externas (`deps: []`):**
   - [package.blood](package.blood) debe permanecer sin dependencias externas.
   - Toda la lógica (compresión Deflate, MD5, RC4, decodificador PNG, codificador CCITT G4, analizador TrueType/Type1, tablas CJK, generación de PDF y XMP) se apoya únicamente en la biblioteca estándar `std` de Blood (`std.bytes`, `Vec`, `std.compress.deflate`, `std.sys.Fs`, etc.).
2. **Fachada amigable como única API pública (`pub`):**
   - Los archivos [src/facade*.blood](src/facade.blood) exportan **toda** la superficie `pub` del paquete.
   - Ninguna firma `pub` de la fachada debe exponer tipos internos del núcleo (`Document`, `Page`, `PdfDict`, `PdfObj`, `ObjRef`, `Error`, etc.); en su lugar usa identificadores opacos `Copy` (`PageId`, `ImageId`, `AnnotationId`, `DestinationId`, `ShadingId`, `AttachmentId`, `IccProfileId`, `OutputIntentId`, `StreamId`, `XObjectId`, `JavaScriptId`, `U3dId`, `View3dId`, `Measure3dId`, `ExDataId`) y errores `PdfError`.
3. **Núcleo interno encapsulado (`priv`):**
   - [lib.blood](lib.blood), los archivos no-fachada de `src/*.blood` y `src/cjk/*.blood` son privados (`priv`) dentro del `namespace bpdf`.
   - En Blood, los archivos hermanos en el mismo paquete y `namespace` comparten acceso a funciones libres y estructuras internas, manteniendo el núcleo oculto para consumidores externos.
   - La prueba `"facade public surface exports no internal core symbols or deprecation markers"` en [src/facade_tests.blood](src/facade_tests.blood) verifica automáticamente que ningún archivo interno exporte símbolos `pub` ni filtre tipos del núcleo en la API pública.
4. **Documentación completamente en español:**
   - Todos los docstrings (`///`), comentarios (`//`), ejemplos y guías deben redactarse en español claro.
   - En los módulos internos, conserva entre paréntesis las referencias a los símbolos y archivos originales de `upstream/libharu` (por ejemplo `(`HPDF_Page_TextOut`)`) para facilitar la trazabilidad con el código C original.

---

## 3. Arquitectura en dos capas

```text
  Código del usuario / Aplicaciones Blood
                    │
                    ▼
  ┌──────────────────────────────────────────────────────┐
  │  Fachada pública (`src/facade*.blood`)               │
  │  • `Pdf` / `PdfPage` (sesión propietaria)            │
  │  • `FontRegistry` y `FontEncodeCache` por documento  │
  │  • Rutas rápidas ASCII y caché de estado de texto    │
  │  • Maquetación (`Table`, cabeceras, pies diferidos)  │
  │  • Traducción a `PdfError` legible en español        │
  └──────────────────────────────────────────────────────┘
                    │  llamadas internas `core_*`
                    ▼
  ┌──────────────────────────────────────────────────────┐
  │  Núcleo PDF privado (`lib.blood`, `src/`, `src/cjk/`)│
  │  • `Document`, `PagesTree`, `Page`, `GStateStack`    │
  │  • Modelo de objetos (`PdfObj`, `PdfDict`, `Xref`)   │
  │  • Streams y flujos de contenido (`MemStream`)       │
  │  • Fuentes Base14, Type1, TrueType (subset) y CID    │
  │  • Imágenes PNG/JPEG/Raw/CCITT, Cifrado RC4, PDF/A   │
  │  • Anotaciones, Outlines, NameDict, Shading, U3D/3D  │
  └──────────────────────────────────────────────────────┘
```

### Cómo funciona la sesión `Pdf` ↔ `PdfPage`

Para evitar referencias mutables externas o conteo de referencias en tiempo de ejecución:
- `Pdf` posee `FacadeState` (el `Document` del núcleo, la caché `FontRegistry`, márgenes por defecto y configuración de pie automático).
- `pdf.begin_page(...)` **mueve** `FacadeState` dentro de `PdfPage` junto con el índice de página `page_idx` y los márgenes de la sesión.
- `p.next_page()` / `p.new_page(...)` añaden una nueva página dentro del mismo `PdfPage` sin salir de la sesión.
- `p.finish()` devuelve el `Pdf` propietario con todo el estado actualizado.
- `pdf.save_to_file(...)`, `pdf.to_bytes()` y `pdf.save_to_stream()` aplican primero el pie diferido `"Página X de Y"` (si se registró con `footer_page_numbers`) antes de delegar en el serializador del núcleo.

### Cómo representa referencias el núcleo (`libharu` en Blood)

En C, `libharu` usa punteros crudos (`HPDF_Page`, `HPDF_Font`, `HPDF_Outline`, etc.). En Blood, para mantener seguridad de memoria, propiedad única y cero GC:
- `Document` almacena colecciones planas (`pages_tree.pages`, `images`, `fonts`, `fontdefs`, `encoders`, `annotations`, `destinations`, `outlines.items`, `shadings`, `icc_profiles`, `embedded_files`, `u3ds`, `views_3d`, etc.) e identifica cada entidad por su **índice `u64`** y/o su **`ObjRef { id, gen }`** en la tabla de referencias cruzadas (`Xref`).
- Las fuentes y tablas de codificación CJK se registran de forma perezosa la primera vez que se solicita cada familia, evitando reservar decenas de kilobytes de tablas cuando solo se genera texto latino.

---

## 4. Mapa de módulos del repositorio

### Fachada pública (`src/facade*.blood`)

| Archivo | Responsabilidad |
|---|---|
| [src/facade.blood](src/facade.blood) | `Pdf`, ciclo de vida, metadatos `/Info`, adjuntos básicos, marcadores/enlaces de documento, `encrypt`, PDF/A e ICC básicos, guardado. |
| [src/facade_page.blood](src/facade_page.blood) | `PdfPage`, `PageId`, `ImageId`, `ShapeStyle`, `PdfPath`, texto con ruta rápida ASCII, párrafos, formas, trazados, imágenes, enlaces y marcadores de página. |
| [src/facade_style.blood](src/facade_style.blood) | `Color`, `TextStyle`, `FontSpec`, `FontRegistry`, `FontEncodeCache` (tablas inversas O(1)/binaria), `Metadata`, `PaperSize`, `Margins`, `ImageFit`, `EncryptionSpec`, `Compression`. |
| [src/facade_geometry.blood](src/facade_geometry.blood) | Tipos de valor `Copy`: `Point`, `Rect`, `Point3D`, `TransMatrix`, `Matrix3D`. |
| [src/facade_error.blood](src/facade_error.blood) | `PdfError`, `PdfError.message` y clasificación de `Error` interno a variantes legibles. |
| [src/facade_layout.blood](src/facade_layout.blood) | `header`, `footer`, `footer_page_numbers`, `horizontal_rule`, `Table` y `TableColumn` con paginación automática. |
| [src/facade_advanced.blood](src/facade_advanced.blood) | Configuración avanzada de documento/visor, `ExtGState`, estado gráfico extendido, operadores `BT`/`ET`, introspección de fuentes/encoders, máscaras/XObjects, destinos, `PageLabels`, adjuntos con metadatos y `Shading`. |
| [src/facade_annotations.blood](src/facade_annotations.blood) | `AnnotationId`, creación en `PdfPage` y configuración completa de anotaciones en `Pdf` (`Text`, `FreeText`, `Line`, `Widget`, `Link`, `Markup`, `Popup`, `Stamp`, `Projection`, `Square`, `Circle`). |
| [src/facade_u3d.blood](src/facade_u3d.blood) | Acciones JavaScript, modelos 3D U3D/PRC, vistas/nodos/cámara/corte transversal 3D, mediciones `3DC`/`PD3` y diccionarios `ExData`. |
| [src/facade_tests.blood](src/facade_tests.blood) | Pruebas de integración de la fachada, validación con herramientas externas, ejecución de `examples/` y auditoría automática de superficie pública. |

### Núcleo interno (`lib.blood`, `src/*.blood`, `src/cjk/*.blood`)

- **Orquestación y base:** [lib.blood](lib.blood) (puentes internos `core_*` y pruebas puras del núcleo), [src/core_tests.blood](src/core_tests.blood) (pruebas de integración del núcleo con acceso a `Host`), [src/consts.blood](src/consts.blood), [src/types.blood](src/types.blood), [src/error.blood](src/error.blood), [src/utils.blood](src/utils.blood).
- **Modelo PDF y serialización:** [src/objects.blood](src/objects.blood) (`PdfObj`, `PdfDict`, `PdfArray`, `ObjRef`, `PdfWriteScratch`), [src/streams.blood](src/streams.blood) (`MemStream` y compresión Flate), [src/xref.blood](src/xref.blood) (tabla de referencias cruzadas y trailer).
- **Documento y navegación:** [src/doc.blood](src/doc.blood), [src/catalog.blood](src/catalog.blood), [src/pages.blood](src/pages.blood), [src/page_ops.blood](src/page_ops.blood), [src/info.blood](src/info.blood), [src/page_label.blood](src/page_label.blood), [src/destination.blood](src/destination.blood), [src/outline.blood](src/outline.blood), [src/namedict.blood](src/namedict.blood).
- **Gráficos, seguridad, PDF/A y 3D:** [src/gstate.blood](src/gstate.blood), [src/ext_gstate.blood](src/ext_gstate.blood), [src/annotation.blood](src/annotation.blood), [src/shading.blood](src/shading.blood), [src/encrypt.blood](src/encrypt.blood), [src/pdfa.blood](src/pdfa.blood), [src/u3d.blood](src/u3d.blood), [src/exdata.blood](src/exdata.blood).
- **Imágenes:** [src/image.blood](src/image.blood) (JPEG, Raw y utilidades), [src/image_png.blood](src/image_png.blood) (decodificador PNG en Blood puro), [src/image_ccitt.blood](src/image_ccitt.blood) (compresión 1-bit CCITT Grupo 4 / T.6).
- **Fuentes y codificaciones:** [src/font.blood](src/font.blood), [src/font_tt.blood](src/font_tt.blood), [src/font_type1.blood](src/font_type1.blood), [src/font_cid.blood](src/font_cid.blood), [src/fontdef.blood](src/fontdef.blood), [src/fontdef_base14.blood](src/fontdef_base14.blood), [src/fontdef_tt.blood](src/fontdef_tt.blood) (incluye subsetting TrueType), [src/fontdef_type1.blood](src/fontdef_type1.blood), [src/fontdef_cid.blood](src/fontdef_cid.blood), [src/encoder.blood](src/encoder.blood), [src/encoder_utf.blood](src/encoder_utf.blood) y las tablas CJK en `src/cjk/`.

---

## 5. Convenciones de código y documentación en Blood

- **Comentarios:** Blood solo admite `//` (comentarios internos) y `///` (docstrings extraíbles por el compilador). No uses `/* ... */` ni `//!`.
- **Consultar la documentación desde terminal:**
  ```bash
  blood map --docs src/facade.blood
  blood show --docs bpdf.Pdf.begin_page
  ```
- **Rendimiento en rutas calientes:**
  - Evita copias innecesarias: usa `std.bytes.Bytes`, slices `[u8]` y vistas (`get_view`) cuando no necesites propiedad.
  - Reutiliza buffers con `.clear()` y predimensiona con `Vec.with_capacity(...)` o `Bytes.with_capacity(...)`.
  - Mantén `Copy` en tipos pequeños de valor (`Rect`, `Point`, `Color`, handles `*Id`).
- **Convenciones de Blood:** consulta `blood guide`, `blood guide std` y `blood guide style` para verificar la sintaxis exacta y los modismos del lenguaje (`mut`, `move`, `needs { ... }`, `fails { ... }`, `try`/`catch`).

---

## 6. Flujo de trabajo para colaborar

1. Crea una rama descriptiva desde `main` (por ejemplo `feat/...`, `fix/...`, `perf/...` o `docs/...`).
2. **Al añadir o ampliar una capacidad:**
   - Implementa o ajusta la lógica base en el módulo correspondiente del núcleo (`priv`).
   - Expón la funcionalidad de alto nivel en `src/facade*.blood` usando tipos seguros de la fachada y `PdfError`, con docstring `///` en español.
   - Añade pruebas unitarias en el módulo del núcleo (si aplica) y pruebas de integración en [src/facade_tests.blood](src/facade_tests.blood).
   - Si es una funcionalidad destacada para usuarios finales, añade o actualiza un ejemplo compilable en [examples/](examples/).
3. **Verificación obligatoria antes de abrir un Pull Request:**
   ```bash
   blood check
   blood lint
   blood test
   ```
   Si dispones en el sistema de `gs`, `pdfinfo`, `pdftotext` o `pdftoppm`, las pruebas de integración los usarán automáticamente para validar la conformidad estructural y el texto extraído de los PDFs generados.
4. **Medir impacto en rendimiento (benchmarks):**
   Si modificas rutas calientes (texto, fuentes, streams, serialización, objetos, cifrado o imágenes), compila y compara frente a `libharu` 2.4.6 en C (`-O3`):
   ```bash
   bash bench/build_bench.sh /tmp/opencode/bpdf-bench
   python3 bench/run_compare.py /tmp/opencode/bpdf-bench 100 3 7
   ```
   Consulta la comparativa base y metodología en [README.md](README.md#comparación-de-rendimiento-vs-libharu-c).
