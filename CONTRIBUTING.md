# Guía de colaboración y arquitectura interna (`bpdf`)

Esta guía está pensada para programadores que quieran **usar**, **extender**, **depurar** o **contribuir** al código de `bpdf`, un portado directo de `libharu` 2.4.6 a Blood puro sin dependencias externas (`deps: []`).

---

## 1. Principios de diseño del repositorio

1. **Cero dependencias externas (`deps: []`):**
   - [package.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/package.blood) debe permanecer sin dependencias externas.
   - Toda la lógica (deflate, MD5, RC4, decodificador PNG, codificador CCITT G4, analizador TrueType/Type1, tablas CJK, generación de PDF y XMP) se apoya únicamente en la biblioteca estándar `std` de Blood (`std.bytes`, `Vec`, `std.compress.deflate`, `std.sys.Fs`, etc.).
2. **Fachada amigable como única API pública (`pub`):**
   - Los archivos [src/facade*.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/facade.blood) exportan **toda** la superficie `pub` del paquete.
   - Ninguna firma `pub` de la fachada debe exponer tipos internos del núcleo (`Document`, `Page`, `PdfDict`, `PdfObj`, `ObjRef`, `Error`, etc.); en su lugar usa identificadores opacos `Copy` (`PageId`, `ImageId`, `AnnotationId`, `DestinationId`, `ShadingId`, `AttachmentId`, `IccProfileId`, `OutputIntentId`, `StreamId`, `XObjectId`, `JavaScriptId`, `U3dId`, `View3dId`, `Measure3dId`, `ExDataId`) y errores `PdfError`.
3. **Núcleo interno encapsulado (`priv`):**
   - [lib.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/lib.blood), los archivos no-fachada de `src/*.blood` y `src/cjk/*.blood` son privados (`priv`) dentro del `namespace bpdf`.
   - En Blood, los archivos hermanos en el mismo paquete y `namespace` comparten acceso a funciones libres y estructuras internas, manteniendo el núcleo oculto para consumidores externos.
   - La prueba `"facade public surface exports no internal core symbols or deprecation markers"` en [src/facade_tests.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/facade_tests.blood) verifica automáticamente que ningún archivo interno exporte símbolos `pub` ni filtre tipos del núcleo en la API pública.
4. **Documentación completamente en español:**
   - Todos los docstrings (`///`), comentarios (`//`), ejemplos y guías deben redactarse en español claro.
   - En los módulos internos, conserva entre paréntesis las referencias a los símbolos y archivos originales de `upstream/libharu` (por ejemplo `(`HPDF_Page_TextOut`)`) para facilitar la trazabilidad con el código C original.

---

## 2. Arquitectura en dos capas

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
- El `Document` almacena colecciones planas (`pages_tree.pages`, `images`, `fonts`, `fontdefs`, `encoders`, `annotations`, `destinations`, `outlines.items`, `shadings`, `icc_profiles`, `embedded_files`, `u3ds`, `views_3d`, etc.) e identifica cada entidad por su **índice `u64`** y/o su **`ObjRef { id, gen }`** en la tabla de referencias cruzadas (`Xref`).
- Las fuentes y tablas de codificación CJK se registran de forma perezosa la primera vez que el usuario solicita cada familia, evitando reservar decenas de kilobytes de tablas cuando solo se genera texto latino.

---

## 3. Mapa de módulos del repositorio

### Fachada pública (`src/facade*.blood`)

| Archivo | Responsabilidad |
|---|---|
| [src/facade.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/facade.blood) | `Pdf`, ciclo de vida, metadatos `/Info`, adjuntos básicos, marcadores/enlaces de documento, `encrypt`, PDF/A e ICC básicos, guardado. |
| [src/facade_page.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/facade_page.blood) | `PdfPage`, `PageId`, `ImageId`, `ShapeStyle`, `PdfPath`, texto con ruta rápida ASCII, párrafos, formas, trazados, imágenes, enlaces y marcadores de página. |
| [src/facade_style.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/facade_style.blood) | `Color`, `TextStyle`, `FontSpec`, `FontRegistry`, `FontEncodeCache` (tablas inversas O(1)/binaria), `Metadata`, `PaperSize`, `Margins`, `ImageFit`, `EncryptionSpec`, `Compression`. |
| [src/facade_geometry.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/facade_geometry.blood) | Tipos de valor `Copy`: `Point`, `Rect`, `Point3D`, `TransMatrix`, `Matrix3D`. |
| [src/facade_error.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/facade_error.blood) | `PdfError`, `PdfError.message` y clasificación de `Error` interno a variantes legibles. |
| [src/facade_layout.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/facade_layout.blood) | `header`, `footer`, `footer_page_numbers`, `horizontal_rule`, `Table` y `TableColumn` con paginación automática. |
| [src/facade_advanced.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/facade_advanced.blood) | Configuración avanzada de documento/visor, `ExtGState`, estado gráfico extendido, operadores `BT`/`ET`, introspección de fuentes/encoders, máscaras/XObjects, destinos, `PageLabels`, adjuntos con metadatos y `Shading`. |
| [src/facade_annotations.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/facade_annotations.blood) | `AnnotationId`, creación en `PdfPage` y configuración completa de anotaciones en `Pdf` (`Text`, `FreeText`, `Line`, `Widget`, `Link`, `Markup`, `Popup`, `Stamp`, `Projection`, `Square`, `Circle`). |
| [src/facade_u3d.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/facade_u3d.blood) | Acciones JavaScript, modelos 3D U3D/PRC, vistas/nodos/cámara/corte transversal 3D, mediciones `3DC`/`PD3` y diccionarios `ExData`. |
| [src/facade_tests.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/facade_tests.blood) | Pruebas de integración de la fachada, validación con herramientas externas, ejecución de `examples/` y auditoría automática de superficie pública. |

### Núcleo interno (`lib.blood`, `src/*.blood`, `src/cjk/*.blood`)

- **Orquestación y base:** [lib.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/lib.blood) (puentes internos `core_*` y tests integrados del núcleo), [src/consts.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/consts.blood), [src/types.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/types.blood), [src/error.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/error.blood), [src/utils.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/utils.blood).
- **Modelo PDF y serialización:** [src/objects.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/objects.blood) (`PdfObj`, `PdfDict`, `PdfArray`, `ObjRef`, `PdfWriteScratch`), [src/streams.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/streams.blood) (`MemStream` y compresión Flate), [src/xref.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/xref.blood) (tabla de referencias cruzadas y trailer).
- **Documento y navegación:** [src/doc.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/doc.blood), [src/catalog.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/catalog.blood), [src/pages.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/pages.blood), [src/page_ops.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/page_ops.blood), [src/info.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/info.blood), [src/page_label.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/page_label.blood), [src/destination.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/destination.blood), [src/outline.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/outline.blood), [src/namedict.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/namedict.blood).
- **Gráficos, seguridad, PDF/A y 3D:** [src/gstate.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/gstate.blood), [src/ext_gstate.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/ext_gstate.blood), [src/annotation.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/annotation.blood), [src/shading.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/shading.blood), [src/encrypt.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/encrypt.blood), [src/pdfa.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/pdfa.blood), [src/u3d.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/u3d.blood), [src/exdata.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/exdata.blood).
- **Imágenes:** [src/image.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/image.blood) (JPEG, Raw y utilidades), [src/image_png.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/image_png.blood) (decodificador PNG en Blood puro), [src/image_ccitt.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/image_ccitt.blood) (compresión 1-bit CCITT Grupo 4 / T.6).
- **Fuentes y codificaciones:** [src/font.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/font.blood), [src/font_tt.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/font_tt.blood), [src/font_type1.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/font_type1.blood), [src/font_cid.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/font_cid.blood), [src/fontdef.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/fontdef.blood), [src/fontdef_base14.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/fontdef_base14.blood), [src/fontdef_tt.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/fontdef_tt.blood) (incluye subsetting TrueType), [src/fontdef_type1.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/fontdef_type1.blood), [src/fontdef_cid.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/fontdef_cid.blood), [src/encoder.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/encoder.blood), [src/encoder_utf.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/encoder_utf.blood) y las tablas CJK en `src/cjk/`.

---

## 4. Convenciones de código y documentación en Blood

- **Comentarios:** Blood solo admite `//` (comentarios internos) y `///` (docstrings extraibles por el compilador). No uses `/* ... */` ni `//!`.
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

## 5. Flujo de trabajo para colaborar

1. **Al añadir o ampliar una capacidad:**
   - Implementa o ajusta la lógica base en el módulo correspondiente del núcleo (`priv`).
   - Expón la funcionalidad de alto nivel en `src/facade*.blood` usando tipos seguros de la fachada y `PdfError`, con docstring `///` en español.
   - Añade pruebas unitarias en el módulo del núcleo (si aplica) y pruebas de integración en [src/facade_tests.blood](file:///mnt/datos-ntfs/Proyectos/bpdf/src/facade_tests.blood).
   - Si es una funcionalidad destacada para usuarios finales, añade o actualiza un ejemplo compilable en [examples/](file:///mnt/datos-ntfs/Proyectos/bpdf/examples).
2. **Verificación obligatoria antes de hacer commit:**
   ```bash
   blood check
   blood lint
   blood test
   ```
   Si dispones en el sistema de `gs`, `pdfinfo`, `pdftotext` o `pdftoppm`, las pruebas de integración los usarán automáticamente para validar la conformidad estructural y el texto extraído de los PDFs generados.
3. **Medir impacto en rendimiento (benchmarks):**
   Si modificas rutas calientes (texto, fuentes, streams, serialización, objetos, cifrado o imágenes), compila y compara frente a `libharu` 2.4.6 en C (`-O3`):
   ```bash
   bash bench/build_bench.sh /tmp/opencode/bpdf-bench
   python3 bench/run_compare.py /tmp/opencode/bpdf-bench 100 3 7
   ```
   Consulta la comparativa base y metodología en [README.md](file:///mnt/datos-ntfs/Proyectos/bpdf/README.md#comparación-de-rendimiento-vs-libharu-c).
