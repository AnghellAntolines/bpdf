# Plan detallado: interfaz de código amigable para `bpdf`

**Estado:** implementado completo (Fases 0–7) en `src/facade*.blood`, `src/facade_tests.blood`, `examples/` y `README.md`. Ajustes de sintaxis respecto al borrador original: `PaperSize` en lugar de `PageSize` (colisión con el enum del núcleo), variantes en `UpperCamel` de Blood (`.All`, `.Helvetica`, etc.) y patrón `begin_page`/`finish` (más alias `add_page`) en lugar de cierre fallible, porque Blood exige parámetros de error genéricos en tipos de cierre; se mantienen `?` y errores `PdfError`. La fachada cubre además todas las acciones avanzadas (anotaciones, U3D/3D, cifrado granular, PDF/A/ICC, etiquetas, destinos, adjuntos, shadings, introspección). El núcleo portado de libharu queda marcado como deprecado mediante comentarios `/// Deprecated:` y cabecera de archivo, conservado solo como implementación interna de la fachada y pendiente de retiro posterior; sus pruebas originales más las de equivalencia siguen en verde.

**Objetivo:** mantener el núcleo completo portado desde `libharu` (`deps: []`, Blood puro) y añadir encima una fachada ergonómica para que crear PDFs comunes requiera pocas líneas, nombres claros y cero conocimiento de las estructuras internas (`Document.pages_tree.pages[...]`, `ObjRef`, `PdfDict`, etc.).

**Principio rector:** la API actual de bajo nivel se conserva como escape hatch avanzado y como base de pruebas; la nueva interfaz delega en ella sin duplicar lógica pesada ni resucitar copias innecesarias por página.

---

## 1. Diagnóstico del estado actual

La API pública actual es una traducción fiel de `libharu` en C:

- Hay ~821 funciones públicas, muchas con prefijos `page_*`, `font_*`, `encoder_*`, `image_*`.
- Crear una página devuelve un `u64` y el uso normal obliga a escribir `doc.pages_tree.pages[page_idx]`.
- Para escribir texto hay que abrir/cerrar `BT`/`ET`, registrar/obtener `Font` con nombre y encoding, fijar tamaño y llamar a `text_out`.
- Las fuentes CJK exigen combinar `use_jp_fonts`, `use_jp_encodings`, `get_font(nombre, .Some(encoding))`.
- Las imágenes se manejan por índice (`doc.images[idx]`) y con llamadas separadas para cargar, crear XObject y dibujar.
- Los errores son códigos/enums de bajo nivel (`Error`, `get_error`, `get_error_detail`) y los `?` obligan a arrastrar el tipo `Error` en cada función.
- El usuario avanzado necesita `PdfDict`, `PdfArray`, `ObjRef`, `MemStream` y reglas de ownership para funciones como anotaciones, formularios, cifrado o adjuntos.

Esto es completo y transparente para el port, pero no es una interfaz “amigable” para el 90 % de los casos: informes, facturas, constancias, reportes con texto, formas e imágenes.

---

## 2. Principios de diseño de la nueva interfaz

1. **Ergonomía por defecto, potencia disponible:** una API corta para casos comunes y acceso al núcleo existente para casos avanzados.
2. **Cero dependencias externas:** sigue `deps: []`; solo `std` de Blood.
3. **Sin exponer internals en el flujo normal:** no devolver índices `u64` ni pedir `doc.pages_tree.pages[idx]` en la fachada.
4. **Ownership y errores claros:** tipos propios de la fachada (`Pdf`, `PdfPage`, `PdfError`, `FontSpec`, `Color`, `TextStyle`, `ImageFit`), con `?` y mensajes de error con contexto.
5. **Costo cero o mínimo sobre el núcleo:** la fachada reutiliza `Document`, `Page`, `Font`, `Image`; no copia fuentes/encoders por página ni recompone bytes.
6. **Nombres consistentes con Blood:** `snake_case` para funciones, `CamelCase` para tipos y enums, sufijos `Options`/`Spec`/`Style` para configuración.
7. **Compatible hacia atrás:** no se renombran ni eliminan las funciones públicas actuales. La fachada vive en archivos nuevos y exporta tipos nuevos sin colisionar con `Page`, `Document`, `Font`, etc.
8. **Documentación ejecutable:** cada ejemplo del README y de los guiones debe compilarse en un test.

---

## 3. API objetivo (experiencia deseada)

### 3.1 Antes (API actual)

```blood
let doc = new_document_with_compression(COMP_ALL)?
let f = get_font(mut doc, FONT_HELVETICA, .Some(ENCODING_WIN_ANSI))?
let p = add_page(mut doc)?
page_begin_text(mut doc.pages_tree.pages[p])?
page_set_font_and_size(mut doc.pages_tree.pages[p], f, 12.0)?
page_text_out(mut doc.pages_tree.pages[p], 72.0, 750.0, "Hola mundo")?
page_end_text(mut doc.pages_tree.pages[p])?
save_to_file(mut doc, "salida.pdf")?
```

### 3.2 Después (fachada propuesta)

```blood
let pdf = Pdf.new()
    .compression(.all)
    .metadata(Metadata {
        title: "Reporte",
        author: "Equipo",
        ..Metadata.default()
    })?

pdf.page(A4, ret p {
    p.text(72.0, 750.0, "Hola mundo", TextStyle {
        font: .helvetica,
        size: 12.0,
        ..TextStyle.default()
    })?
})?

pdf.save_to_file("salida.pdf")?
```

Variante aún más corta para tareas comunes:

```blood
Pdf.new()
    .compression(.all)
    .page(A4, { |p|
        p.title("Reporte mensual")?
        p.paragraph(Rect.new(50.0, 100.0, 545.0, 750.0),
            "Texto largo que se ajusta automáticamente al ancho...",
            TextStyle.default().size(11.0))?
        p.image_file("logo.png", 50.0, 760.0, 80.0, 40.0, .contain)?
    })?
    .save_to_file("reporte.pdf")?
```

> La sintaxis exacta de cierres se ajustará a las reglas vigentes de Blood; lo importante es que la fachada oculte `begin_text/end_text`, la obtención de fuentes y el acceso a `pages_tree`.

### 3.3 Tipos principales de la fachada

- `Pdf`: dueño del `Document` y de configuración de alto nivel.
- `PdfPage`: identificador seguro de página (`newtype` sobre `u64`) con métodos delegados, sin exponer el índice al usuario.
- `PageSize`: enum cómodo (`A4`, `A3`, `Letter`, `Legal`, `Custom(width, height)`), mapeado a `PageSize`/dimensiones del core.
- `Color`: enum/constructores (`Color.rgb(r,g,b)`, `Color.cmyk(c,m,y,k)`, `Color.gray(v)`, `Color.black()`, `Color.white()`).
- `TextStyle`: fuente, tamaño, color, alineación, `leading`, `char_space`, `word_space`, `wordwrap`.
- `FontSpec`: fuente estándar (`Helvetica`, `Times`, `Courier`, variantes bold/italic), o `FontSpec.file(...)` / `FontSpec.memory(...)`, y helpers CJK (`FontSpec.jp_mincho()`, etc.).
- `Metadata`, `OutlineSpec`, `LinkSpec`, `EncryptionSpec`, `ImageFit` (`contain`, `cover`, `stretch`, `center`).
- `PdfError`: error de fachada con variante del error de core y contexto legible (`PathOutOfRange`, `FontNotFound`, `ImageDecodeFailed`, `Io`, etc.).

---

## 4. Arquitectura de archivos propuesta

No tocar la lógica del port existente salvo bugs puntuales; crear capa nueva:

- `src/facade.blood` — `Pdf`, builders, configuración, guardado, metadatos, cifrado.
- `src/facade_page.blood` — `PdfPage`, operaciones de página, alto nivel de texto/formas/imágenes.
- `src/facade_style.blood` — `Color`, `TextStyle`, `FontSpec`, `Metadata`, `PageSize`, enums de opciones.
- `src/facade_error.blood` — `PdfError`, conversión desde `Error` del core.
- `src/facade_layout.blood` (fase posterior) — `paragraph`, `Table`, encabezados/pies, numeración de páginas.
- `src/facade_tests.blood` — pruebas de integración de la fachada escenario por escenario.
- `examples/` — ejemplos compilables: `hola_mundo.blood`, `factura.blood`, `reporte_cjk.blood`, `imagenes.blood`, `libro_con_indice.blood`.
- `README.md` — inicio rápido, instalación, ejemplos y tabla de equivalencias API amigable ↔ API core.

Regla: las funciones de `lib.blood` existentes no se rompen; la fachada se exporta desde el mismo paquete `bpdf` y se documenta como “API amigable recomendada”.

---

## 5. Plan por fases

### Fase 0 — Inventario y contrato de compatibilidad

**Tareas**
- [x] Congelar la lista de funciones públicas actuales y añadir test que verifique que siguen compilando.
- [x] Definir nombres definitivos de tipos de fachada y evitar colisiones con `Page`, `Document`, `Font`.
- [x] Crear `src/facade*.blood` vacíos con tipos base y pruebas de compilación.
- [x] Añadir en `AGENTS.md`/README la regla: “toda funcionalidad nueva de alto nivel va en la fachada”.

**Aceptación**
- `blood check`, `blood lint`, `blood test` verdes; 0 cambios de comportamiento en API core.

### Fase 1 — Ciclo de vida de documento y páginas

**API objetivo**
- `Pdf.new() -> Pdf`
- `Pdf.compression(.none | .text | .metadata | .all) -> Pdf`
- `Pdf.metadata(Metadata) -> Pdf fails { PdfError }`
- `Pdf.page(PageSize, |PdfPage| ...) -> Pdf fails { PdfError }` o `Pdf.add_page(PageSize) -> PdfPage`
- `Pdf.page_count() -> u64`
- `Pdf.save_to_file(path)`, `Pdf.to_bytes()`, `Pdf.save_to_stream()`
- `PdfPage.set_margins(...)` / helpers de dimensiones.

**Tareas**
- [x] `Pdf` encapsula `Document` y expone constructor seguro.
- [x] `PdfPage` mantiene `page_index` + referencia controlada; todos los métodos evitan `doc.pages_tree.pages[...]` en el código del usuario.
- [x] Implementar `PageSize` (`A4`, `A3`, `Letter`, `Legal`, `Custom`) con orientación vertical/horizontal.
- [x] Envolver errores de core en `PdfError` con mensajes legibles.
- [x] Tests: documento vacío, multipágina, tamaños, metadatos, guardar a archivo y a bytes; validar con `pdfinfo`.

**Aceptación**
- Un PDF de una página con metadatos se genera en ≤ 8 líneas de código de usuario.
- `gs`/`pdfinfo` aceptan el resultado.

### Fase 2 — Texto y fuentes

**API objetivo**
- `FontSpec.helvetica()`, `.helvetica_bold()`, `.times_roman()`, `.courier()`, variantes oblique/bolditalic.
- `FontSpec.from_file(path, embedding)` / `FontSpec.from_memory(bytes, embedding)` / `FontSpec.type1(...)`.
- `FontSpec.jp()/kr()/cns()/cnt()` + encoding automático según idioma.
- `PdfPage.text(x, y, text, TextStyle)`.
- `PdfPage.text_centered(rect, text, TextStyle)`, `text_right(...)`, `paragraph(rect, text, TextStyle)` con salto de línea y ajuste.
- `PdfPage.text_width(text, TextStyle)`, `measure_text(...)`.
- `TextStyle` con tamaño, color, alineación, `leading`, `char_space`, `word_space`, `wordwrap`, `render_mode`.

**Tareas**
- [x] Resolver y cachear fuentes por `Pdf` a partir de `FontSpec` (sin duplicar `get_font` en cada llamada).
- [x] Registrar automáticamente `use_jp_fonts/encodings`, etc. al pedir una `FontSpec` CJK.
- [x] Implementar `text` envolviendo `begin_text`/`set_font_and_size`/`text_out`/`end_text` y reutilizando `Page.show_text` para que el subsetting TrueType y el manejo CJK sigan funcionando.
- [x] Implementar `paragraph` con `measure_text`/`text_rect` del core; preservar alineación y salto de línea.
- [x] Tests: Base14, WinAnsi con acentos, UTF-8, TTF incrustado, CJK JP/KR/CNS/CNT, alineación y medición; validar con `pdftotext`.

**Aceptación**
- Escribir texto simple no exige `begin_text`, `get_font` ni `set_font_and_size` visibles.
- Resultados de ancho y PDF equivalentes a la API core en los casos de prueba.

### Fase 3 — Formas, colores y estado gráfico

**API objetivo**
- `PdfPage.fill_rect(rect, Color)`, `stroke_rect(rect, Color, width)`, `line(x1,y1,x2,y2,Color,width)`, `circle(...)`, `ellipse(...)`.
- `PdfPage.path()` con builder: `move_to`, `line_to`, `curve_to`, `close`, `fill`, `stroke`, `fill_stroke`.
- `PdfPage.set_fill(Color)`, `set_stroke(Color)`, `set_line_width(width)`, `save()/restore()`.
- `PdfPage.image_placeholder` no; imágenes en Fase 4.

**Tareas**
- [x] Mapear `Color` a `set_rgb_fill`, `set_cmyk_fill`, `set_gray_fill` y equivalentes de trazo.
- [x] Envolver operadores de camino y paint del core sin estados inválidos.
- [x] Tests: rectángulos, líneas, círculos, path cerrado, colores RGB/CMYK/gray, `gsave/grestore`.

**Aceptación**
- Dibujar una figura rellena y con borde toma ≤ 3 llamadas.
- PDF válido con `gs`.

### Fase 4 — Imágenes y XObjects

**API objetivo**
- `PdfPage.image_file(path, x, y, w, h, ImageFit)` con detección automática PNG/JPEG.
- `PdfPage.image_memory(bytes, format, x, y, w, h, ImageFit)`.
- `PdfPage.image_raw(...)` y `Pdf.image_loaded(...)`.
- `ImageFit` calcula posición/tamaño sin deformar (`contain`, `cover`, `stretch`, `center`).

**Tareas**
- [x] Cargar imágenes usando `load_png_image_from_file/mem`, `load_jpeg_image_from_file/mem` y `load_raw_*`.
- [x] Crear XObject y dibujar con `page_draw_image` reutilizando el `Image` cargado.
- [x] Implementar cálculo de `ImageFit` respetando relación de aspecto.
- [x] Tests: PNG/JPEG/raw, distintos `ImageFit`, máscara simple; comparar dimensiones con `pdfinfo`/`gs`.

**Aceptación**
- Insertar una imagen desde archivo requiere una sola llamada.
- PDF válido y tamaño de página/dibujo correcto.

### Fase 5 — Utilidades de composición (opcional recomendada)

**API objetivo**
- `PdfPage.header(text, TextStyle)` / `footer(...)` con numeración `Página X de Y`.
- `PdfPage.paragraph_rect(...)` con estilos.
- `Table` básico: columnas con ancho, encabezado, filas, bordes opcionales y ajuste de texto.
- `PdfPage.horizontal_rule(y, Color)`, `PdfPage.box(rect, ...)`.

**Tareas**
- [x] Diseñar `Table` como estructura de datos independiente que dibuja usando primitivas de Fases 2 y 3.
- [x] Soportar paginación automática básica (nueva página al agotar espacio) manteniendo un cursor de layout.
- [x] Tests: factura simple con tabla, encabezado/pie, varias páginas; validación con `pdftotext` y `gs`.

**Aceptación**
- Una factura de ejemplo con tabla y totales cabe en un ejemplo de ≤ 80 líneas.

### Fase 6 — Funciones avanzadas encapsuladas

**API objetivo**
- `Pdf.outline(OutlineSpec)` / `PdfPage.bookmark(title)`.
- `Pdf.link(page, rect, url)` / `Pdf.link_page(page, rect, target_page)`.
- `Pdf.attach_file(path, name)` / `Pdf.attach_bytes(name, bytes)`.
- `Pdf.encrypt(EncryptionSpec { owner, user, permissions })`.
- `Pdf.set_pdfa(PdfAConformance)` y perfiles ICC con helpers.
- `PdfPage.set_background(Color)` / `PdfPage.set_rotation(deg)`.

**Tareas**
- [x] Envolver destinos, outlines, anotaciones y adjuntos usando los wrappers actuales de `Document`.
- [x] Exponer `EncryptionSpec` sin obligar a manipular `EncryptDict` ni llamar a `prepare_encryption` manualmente.
- [x] Tests: PDF cifrado con contraseña, bookmark, link URI, adjunto, PDF/A básico; validar con `pdfinfo`/`gs`.

**Aceptación**
- Cada caso avanzado se expresa en ≤ 5 líneas de fachada.
- Los PDFs siguen pasando validación externa.

### Fase 7 — Documentación, ejemplos y rendimiento

**Tareas**
- [x] `README.md` con:
  - Instalación/registro del paquete Blood.
  - Inicio rápido de 10 líneas.
  - Guía de texto, fuentes, CJK, imágenes, tablas, cifrado.
  - Tabla “quiero hacer X → llamada de fachada / llamada core”.
  - Nota de que la API core sigue disponible para casos avanzados.
- [x] `examples/` compilables y cubiertos por `blood test` (o script de verificación).
- [x] Comentarios `///` en cada función pública de la fachada con ejemplo mínimo.
- [x] Medir que la fachada no degrada el rendimiento del core:
  - Reutilizar el benchmark existente o un microbenchmark de fachada.
  - Criterio: sin regresión >10 % en los escenarios principales respecto a la API core actual.
- [x] Revisar `blood lint` y `blood check`; mantener 0 hallazgos.

**Aceptación**
- Un usuario nuevo puede generar un PDF con texto e imagen siguiendo solo el README.
- Todos los ejemplos compilan y generan PDFs válidos con `gs`.

---

## 6. Estrategia de pruebas

1. **Pruebas unitarias de fachada** (`src/facade_tests.blood`):
   - Cada constructor/opción produce el PDF esperado y errores legibles en casos inválidos.
2. **Pruebas de equivalencia**:
   - Generar el mismo contenido con API core y con fachada; comparar texto extraído con `pdftotext` y estructura básica (`/Type`, `/Size`, páginas).
3. **Validación externa**:
   - `pdfinfo`, `gs -sDEVICE=nullpage`, `pdftotext` donde estén disponibles, y `pdftoppm` para render.
4. **Pruebas de compilación de ejemplos**:
   - Añadir un test o script que compile/ejecute cada ejemplo de `examples/`.
5. **Pruebas de rendimiento**:
   - Mantener el runner actual como guardia; la fachada debe delegar en el core sin copias nuevas.

---

## 7. Riesgos y mitigaciones

- **Ownership de Blood en cierres de página:** si pasar una página a un closure complica los préstamos mutables, ofrecer también el patrón `let p = pdf.add_page(A4)?; pdf.page_text(p, ...)?;` con `PdfPage` manejable por índice encapsulado.
- **Colisiones de nombres:** no reutilizar `Page`, `Document`, `Font`; usar `Pdf`, `PdfPage`, `FontSpec`, `TextStyle`.
- **Rendimiento:** evitar que la fachada haga `clone_lightweight` por operación de texto; cachear `Font` en `Pdf` y delegar en `Page.set_font_and_size` una vez por cambio de estilo.
- **CJK:** no duplicar lógica de `use_*`; que `FontSpec` los registre de forma perezosa y compatible con encodings ya registrados.
- **Errores:** no tragar errores del core; convertir preservando detalle en `PdfError`.
- **Alcance infinito:** las utilidades de layout son fases posteriores; primero cerrar Fases 1–4 con ejemplos reales.

---

## 8. Definición de “terminado”

La interfaz amigable se considera lista cuando:

- Un “Hola mundo” con A4, Helvetica 12, metadatos y guardado ocupa ≤ 10 líneas.
- Insertar texto, forma e imagen no requiere importar ni nombrar tipos internos del port.
- Los casos CJK y TTF incrustado funcionan con una sola configuración de fuente.
- Errores comunes (archivo inexistente, fuente no registrada, coordenadas inválidas) devuelven `PdfError` legible.
- La API core anterior sigue intacta y con sus 99+ pruebas en verde.
- `README.md` y `examples/` permiten empezar sin leer el código del core.
- El benchmark no muestra regresión significativa frente a la API core actual.
