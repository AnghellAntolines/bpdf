# bpdf — PDF en Blood puro con fachada amigable

`bpdf` es un portado completo de `libharu` 2.4.6 a Blood puro (`deps: []`, solo
la biblioteca estándar `std`). Sobre el núcleo de bajo nivel se ofrece una
**API amigable** para generar informes, facturas, constancias y reportes sin
tocar estructuras internas.

- **Núcleo (`lib.blood` + `src/*.blood`)**: fidelidad 1:1 con `libharu`
  (~821 funciones públicas: `new_document`, `add_page`, `page_text_out`,
  `load_png_image_from_file`, anotaciones, formularios, cifrado, PDF/A, CJK,
  U3D, etc.).
- **Fachada (`src/facade*.blood`)**: `Pdf`, `PdfPage`, `TextStyle`, `FontSpec`,
  `Color`, `Table`, `Metadata`, `EncryptionSpec`, `PdfError`, etc. Delega en el
  núcleo y cachea fuentes por documento.

## Inicio rápido (10 líneas)

```blood
provide { std.sys.Host } {
    let pdf = Pdf.new()
        .compression(.All)
        .metadata(Metadata { title: "Reporte", author: "Equipo", ..Metadata.default() })?
    let p = pdf.begin_page(.A4)?
    p.text(72.0, 750.0, "Hola mundo", TextStyle { font: .Helvetica, size: 12.0, ..TextStyle.default() })?
    let pdf = p.finish()
    pdf.save_to_file("salida.pdf")?
}
```

`provide { std.sys.Host }` aporta acceso a archivos (`Fs`), procesos y consola;
es necesario cuando se guarda a disco, se cargan fuentes/imágenes de archivo o
se dibuja texto (porque una `FontSpec` puede cargar un TTF desde disco).

### Ciclo de vida de páginas

Una página se crea con `begin_page` (o su alias `add_page`) y se cierra con
`finish`. El `PdfPage` es dueño temporal del estado del documento, así que los
métodos de página no necesitan préstamos mutables externos:

```blood
let p = pdf.begin_page(.A4)?
let p1_id = p.id()
p.text(72.0, 760.0, "Página 1", TextStyle.default().size(14.0))?
p.next_page()?                 // misma página, misma orientación y márgenes
p.text(72.0, 760.0, "Página 2", TextStyle.default().size(14.0))?
let pdf = p.finish()
```

Tamaños: `.A3`, `.A4`, `.A5`, `.Letter`, `.Legal`, `.B4`, `.B5`,
`.Executive`, `.Us4x6`, `.Us4x8`, `.Us5x7`, `.Comm10`, `.Custom { width, height }`.
Orientación: `begin_page_oriented(size, .Landscape)` o `begin_landscape_page(size)`.
Márgenes: `set_margins(Margins.all(40.0))`, `set_margins_sides(l, b, r, t)`,
`content_rect()`.

> Nota de nombres: la fachada usa `PaperSize` en lugar de `PageSize` porque el
> núcleo ya exporta `bpdf.PageSize`. Los variantes siguen `UpperCamel` de Blood
> (`.All`, `.Helvetica`, `.Landscape`). El patrón `begin_page`/`finish` sustituye
> al hipotético cierre `Pdf.page(size, { |p| ... })` porque en Blood un tipo de
> cierre no puede fijar un error concreto y el cierre necesitaría argumentos de
> tipo explícitos; `begin_page`/`finish` mantiene `?` y errores `PdfError` sin
> fricción.

## Texto y fuentes

```blood
let titulo = TextStyle.default()
    .font(FontSpec.helvetica_bold())
    .size(18.0)
    .color(Color.rgb(0.1, 0.2, 0.4))
p.title("Informe anual")?
p.text(72.0, 720.0, "Café y España en WinAnsi", TextStyle.default().size(12.0))?
p.paragraph(
    Rect.new(72.0, 550.0, 520.0, 700.0),
    "Texto largo que se ajusta automáticamente al ancho del rectángulo y respeta la alineación elegida.",
    TextStyle.default().size(11.0).align(.Justify),
)?
p.text_centered(Rect.new(72.0, 500.0, 520.0, 540.0), "Centrado", TextStyle.default().size(12.0))?
p.text_right(Rect.new(72.0, 460.0, 520.0, 500.0), "A la derecha", TextStyle.default().size(12.0))?
```

`TextStyle` incluye `font`, `size`, `color`, `align` (`.Left`, `.Right`,
`.Center`, `.Justify`), `leading`, `char_space`, `word_space`, `wordwrap` y
`render_mode`.

`FontSpec`:

| Fuente | Llamada |
|---|---|
| Base14 | `FontSpec.helvetica()`, `.helvetica_bold()`, `.helvetica_oblique()`, `.helvetica_bold_oblique()`, `.times_roman()`, `.times_bold()`, `.times_italic()`, `.times_bold_italic()`, `.courier()`, `.courier_bold()`, `.courier_oblique()`, `.courier_bold_oblique()`, `.symbol()`, `.zapf_dingbats()` |
| TTF/OTF archivo | `FontSpec.from_file("fuente.ttf", true)` (embedding/subsetting) |
| TTF colección | `FontSpec.from_file2("fuente.ttc", 0, true)` |
| TTF memoria | `FontSpec.from_memory(bytes, true)` |
| Type1 | `FontSpec.type1("foo.afm", .Some("foo.pfb"))` |
| Nombre libre | `FontSpec.named("Helvetica", .Some(ENCODING_WIN_ANSI))` |
| CJK | `FontSpec.jp()`, `.kr()`, `.cns()`, `.cnt()`, o `.cjk(lang, nombre, encoding)` |

Las fuentes se resuelven y cachean por documento (`FontRegistry`). Los textos
se pasan como `str` UTF-8: la fachada los convierte a WinAnsi/encoding
single-byte, a UTF-8 CMap para TTF, o a bytes CMap (SJIS/GBK/Big5…) para CJK.
Los `use_*_fonts`/`use_*_encodings` se registran de forma perezosa la primera
vez que se usa cada familia CJK.

Métricas: `p.text_width(text, style)` y `p.measure_text(text, style, width, wordwrap)`.

## Colores, formas y estado gráfico

```blood
p.fill_rect(Rect.new(50.0, 650.0, 250.0, 730.0), Color.rgb(0.2, 0.4, 0.8))?
p.stroke_rect(Rect.new(270.0, 650.0, 450.0, 730.0), Color.cmyk(0.0, 0.8, 0.8, 0.1), 2.0)?
p.line(50.0, 620.0, 450.0, 620.0, Color.gray(0.3), 1.0)?
p.fill_circle(100.0, 560.0, 30.0, Color.rgb(0.9, 0.3, 0.1))?
p.circle(180.0, 560.0, 30.0, ShapeStyle.both(Color.white(), Color.black(), 1.0))?
p.fill_ellipse(300.0, 560.0, 50.0, 25.0, Color.rgb(0.4, 0.6, 0.9))?

let path = p.path()
    .move_to(60.0, 450.0)
    .line_to(180.0, 450.0)
    .line_to(120.0, 520.0)
    .close()
p.fill_stroke_path(path, Color.rgb(0.9, 0.7, 0.2), Color.black(), 1.0)?

p.save()?
p.set_fill(Color.rgb(1.0, 0.0, 0.0))?
p.set_stroke(Color.black())?
p.set_line_width(2.0)?
// ... dibujar ...
p.restore()?
```

- `Color.rgb(r,g,b)`, `Color.cmyk(c,m,y,k)`, `Color.gray(v)`,
  `Color.black()`, `Color.white()`.
- `ShapeStyle.filled(color)`, `.outlined(color, width)`, `.both(fill, stroke, width)`.
- `PdfPage.path()` devuelve un `PdfPath` fluido (`move_to`, `line_to`,
  `curve_to`, `close`). Se pinta con `fill_path`, `stroke_path`,
  `fill_stroke_path` o `draw_path`.
- `horizontal_rule(y, color)`, `box(rect, style)`, `header(text, style)`,
  `footer(text, style)`, `footer_page_numbers(style)`, `set_background(color)`,
  `set_rotation(deg)`.

## Imágenes

```blood
p.image_file("logo.png", 50.0, 760.0, 80.0, 40.0, .Contain)?
p.image_file("foto.jpg", 150.0, 760.0, 80.0, 40.0, .Cover)?
p.image_memory(png_bytes, .Auto, 250.0, 760.0, 80.0, 40.0, .Stretch)?
p.image_raw(pixels, 3, 2, .Rgb, 8, 350.0, 760.0, 80.0, 40.0, .Contain)?

let id = p.load_image_file("grafico.png")?
p.image_loaded(id, 50.0, 650.0, 100.0, 100.0, .Center)?
```

- `ImageFit`: `.Contain` (cabe sin deformar), `.Cover` (cubre y recorta),
  `.Stretch` (estira), `.Center` (tamaño natural centrado).
- `ImageFormat`: `.Auto`, `.Png`, `.Jpeg`.
- `ImageId` se puede reutilizar en páginas posteriores del mismo documento.

## Tablas, encabezados y paginación

```blood
let table = Table.new([
    TableColumn.new("Producto", 260.0, .Left),
    TableColumn.new("Cant.", 60.0, .Right),
    TableColumn.new("Importe", 100.0, .Right),
])
table.border = .Some(Color.gray(0.6))
table.add_row(["Diseño gráfico", "1", "250.00"])
table.add_row(["Desarrollo", "2", "600.00"])
let bottom = p.table(p.margins().left, 720.0, table)?
```

`Table` ajusta el texto por celda, calcula alturas, dibuja bordes opcionales y
crea una nueva página automáticamente (repitiendo la cabecera) cuando la fila no
cabe sobre el margen inferior. `footer_page_numbers(style)` registra el pie
`Página X de Y` que se dibuja en todas las páginas al guardar o serializar.

## CJK, UTF-8 y TTF incrustado

```blood
// Japonés con registro automático de fuentes/encodings CID.
p.text(60.0, 760.0, "日本語テスト こんにちは世界",
    TextStyle.default().font(FontSpec.jp()).size(16.0))?

// TTF incrustado con subsetting; el texto se pasa en UTF-8.
p.text(60.0, 720.0, "Unicode listo",
    TextStyle.default().font(FontSpec.from_file("fuente.ttf", true)).size(14.0))?
```

## Cifrado, marcadores, enlaces, adjuntos y PDF/A

```blood
// Marcadores y enlaces
let id1 = p.id()
let bm = p.bookmark("Capítulo uno")?
p.link_uri(Rect.new(60.0, 700.0, 260.0, 730.0), "https://libharu.org")?
p.next_page()?
p.link_page(Rect.new(60.0, 700.0, 260.0, 730.0), id1)?

// A documentos avanzados desde Pdf
let _bm2 = pdf.outline(OutlineSpec.new("Capítulo dos", id2))?
pdf.link(id2, Rect.new(60.0, 660.0, 260.0, 690.0), "https://example.com")?
pdf.attach_bytes("nota.txt", std.bytes.of_str("adjunto").view_of())?
pdf.attach_file("ruta/al/archivo.pdf")?
pdf.attach_file_as("ruta/local.txt", "nombre-interno.txt")?

// Cifrado RC4
pdf.encrypt(EncryptionSpec {
    owner: "owner",
    user: "lector",
    permissions: Permissions { print: true, copy: false, edit: false, edit_all: false },
    mode: .Rc4_128,
})?

// PDF/A con perfil ICC
pdf.set_pdfa(.A3b)?
pdf.add_pdfa_xmp_extension("<rdf:Description .../>")?
pdf.add_icc_profile_file("upstream/libharu/demo/pdf_a/device_rgb.icc", 3, "sRGB")?
```

## Cobertura avanzada de la fachada

- **Documento:** `pdf_version`, `set_pdf_version`, `page_layout`, `page_mode`,
  `viewer_preferences`, `set_pages_per_node`, `info/set_info/set_info_bytes`,
  `set_info_date`, `insert_page_before`, `remove_page`, `set_current_page`,
  `current_page`, `reset`, `free_document`, `free_document_all`,
  `save_to_stream`, `reset_stream`, `read_stream`.
- **Estado gráfico:** `set_alpha`, `set_blend_mode`, `set_ext_gstate`,
  `set_line_cap`, `set_line_join`, `set_miter_limit`, `set_dash`, `set_flatness`,
  `concat`/`translate`/`scale`/`rotate`, `gsave`/`grestore` (`save`/`restore`).
- **Texto avanzado:** `begin_text(style)`/`end_text`, `show_text*`,
  `show_text_array`, `show_text_with_advance`, `move_text_pos`,
  `set_text_matrix`, `move_to_next_line`, `text_bytes`, `paragraph_bytes`,
  `text_width_bytes`, `measure_text_bytes`, `active_text_width`,
  `active_font_metrics`.
- **Color/introspección:** espacios de color (`set_fill_color_space`,
  componentes, patrones), `set_rendering_intent`, `font_metrics`,
  `font_advance`, `encoder_info`, `encoder_unicode`, `encoder_byte_type`,
  `encoder_is_jww_head`, y getters de estado de página.
- **Imágenes/XObjects:** máscaras (`image_set_mask_flag`,
  `image_set_color_mask`, `image_add_smask`, `image_set_mask_image`),
  `image_set_rendering_intent`, colorspaces de imagen, `image_info`,
  `load_png_lazy`, `load_raw_file`, `load_raw_memory`, `load_ccitt_image`,
  forms XObject (`create_white_rect_form`, `create_image_form`,
  `execute_xobject`), streams de contenido (`new_content_stream`,
  `insert_shared_content_stream`, `set_stream_filter`).
- **Anotaciones:** creación en página (`add_text_note`, `add_free_text`,
  `add_line_note`, `add_widget`, `add_link`, `add_uri_link`,
  `add_text_markup`, `add_popup`, `add_stamp`, `add_projection`, `add_square`,
  `add_circle`) y configuración por `AnnotationId` en `Pdf`
  (`annotation_*`, colores, bordes, flags, intentos, callouts, leader/caption,
  popup, JavaScript, vista 3D y ExData).
- **Adjuntos, marcadores y destinos:** handles `AttachmentId`,
  `DestinationId`, metadatos completos de adjuntos
  (`attachment_set_name/description/subtype/relationship/size/fechas`),
  `add_destination`, modos `XYZ/Fit/FitH/FitV/FitR/FitB/FitBH/FitBV`,
  `set_open_action`, `bookmark_info`, `bookmark_set_opened/destination`,
  `add_bookmark_bytes`.
- **PDF/A e ICC:** `load_icc_file/mem`, `add_output_intent`,
  `add_custom_output_intent`, `register_output_intent`, `pdfa_generate_id`,
  `pdfa_add_xmp_metadata`, `clear_pdfa_xmp_extensions`.
- **3D/U3D/JavaScript:** `add_javascript(_file)`, `add_u3d_memory/file`,
  `u3d_*`, `add_3d_view`, `view_*` (nodos, luces, cámara, proyección,
  sección transversal), `add_3d_annotation`, `add_3d_measure_3dc/pd3`,
  `view_add_measure`, `measure_*`, `add_3d_exdata`,
  `exdata_set_measurement`.
- **Shading y cifrado granular:** `add_shading`, `shading_add_vertex_rgb`,
  `set_shading`, `enable_encryption`, `disable_encryption`, `set_passwords`,
  `set_permissions`, `set_encryption_mode`.

## Errores

La fachada convierte errores del núcleo en `PdfError` legible:

```blood
let res: Result<ImageId, PdfError> = try p.load_image_file("no/existe.png")
match res {
    .Ok(id) => { /* usar id */ }
    .Err(e) => std.sys.Stdio.eprintln(PdfError.message(e))?,
}
```

Variantes: `Io`, `FontNotFound`, `ImageDecodeFailed`, `PathOutOfRange`,
`LayoutOverflow`, `InvalidArgument` y `Core` (preserva el `Error` original).
`PdfError.from_error(error, contexto)` clasifica el error y
`PdfError.message(e)` devuelve un mensaje en español.

## Equivalencias fachada ↔ núcleo

| Quiero hacer… | Fachada amigable | Núcleo (`libharu` portado) |
|---|---|---|
| Crear documento | `Pdf.new()` | `new_document()` / `Document.new()` |
| Comprimir | `.compression(.All)` | `set_compression_mode(mut doc, COMP_ALL)` |
| Metadatos | `.metadata(Metadata { .. })` | `set_info_attr(mut doc, .Title, ...)` |
| Añadir página | `pdf.begin_page(.A4)` / `pdf.add_page(.A4)` | `add_page(mut doc)` + `doc.pages_tree.pages[idx]` |
| Tamaño/orientación | `begin_page_oriented(.Letter, .Landscape)` | `page_set_size(mut page, .Letter, .Landscape)` |
| Texto simple | `p.text(x, y, txt, TextStyle.default())` | `page_begin_text`, `get_font`, `page_set_font_and_size`, `page_text_out`, `page_end_text` |
| Párrafo con ajuste | `p.paragraph(rect, txt, style)` | `page_text_rect(...)` dentro de `BT`/`ET` |
| Medir texto | `p.text_width(txt, style)` | `page_text_width` tras fijar fuente |
| Fuente TTF embebida | `FontSpec.from_file(path, true)` | `load_ttfont_from_file` + `get_font(..., UTF-8)` |
| Fuente CJK | `FontSpec.jp()` | `use_jp_fonts`, `use_jp_encodings`, `get_font(FONT_MS_*...)` |
| Color/rectángulo | `p.fill_rect(rect, Color.rgb(...))` | `page_set_rgb_fill`, `page_rectangle`, `page_fill` |
| Línea/círculo | `p.line(...)`, `p.circle(...)` | `page_move_to`, `page_line_to`, `page_circle`, `page_stroke` |
| Imagen archivo | `p.image_file(path, x, y, w, h, .Contain)` | `load_png/jpeg_image_from_file` + `page_draw_image` |
| Guardar | `pdf.save_to_file(path)` | `save_to_file(mut doc, path)` |
| Bytes | `pdf.to_bytes()` | `get_contents(mut doc)` |
| Marcador | `p.bookmark("Título")` | `page_create_destination`, `create_outline`, `outline_set_destination` |
| Enlace URI/página | `p.link_uri`, `p.link_page` | `page_create_uri_link_annot`, `page_create_link_annot` |
| Adjunto | `pdf.attach_bytes(name, data)` | `attach_file_from_mem` |
| Cifrado | `pdf.encrypt(EncryptionSpec { .. })` | `set_password`, `set_permission`, `set_encryption_mode` |
| PDF/A | `pdf.set_pdfa(.A3b)` + ICC | `set_pdfa_conformance`, `load_icc_profile_from_file`, `append_output_intents` |
| Tabla | `p.table(x, y, table)` | composición manual con rectángulos y `page_text_rect` |

La fachada cubre **todas las acciones del port de libharu**: configuración de
documento (versión, layout, modo, preferencias, metadatos, gestión de páginas),
estado gráfico extendido, operadores avanzados de página/texto/color,
introspección de fuentes y encoders, imágenes/máscaras/XObjects, cifrado
granular, PDF/A e ICC, etiquetas de página, destinos/OpenAction, marcadores,
adjuntos con metadatos, **todas las anotaciones** (texto, FreeText, línea,
widget, enlace, marcado, popup, sello, proyección, cuadrado, círculo y 3D),
shadings Type-4, JavaScript, U3D/PRC, vistas/nodos 3D, mediciones 3DC/PD3 y
ExData.

El código heredado del port de libharu (`lib.blood` y `src/*.blood` que no son
`facade*.blood`) queda **marcado como deprecado** en sus declaraciones y
cabeceras de archivo. Blood 0.0.28 no dispone todavía de atributo
`@deprecated`, por lo que la marca es documental (`/// Deprecated: ...`); la
API heredada permanece pública únicamente porque la fachada y los tests
originales delegan en sus métodos internos. El código nuevo debe usar solo la
fachada; la retirada/ocultación física del núcleo queda planificada para una
fase posterior.

## Ejemplos compilables

En `examples/`:

- `hola_mundo.blood` — mínimo con metadatos y texto.
- `factura.blood` — factura con tabla paginada, totales y pie numerado.
- `reporte_cjk.blood` — japonés, coreano y chino simplificado/tradicional.
- `imagenes.blood` — PNG, JPEG y Raw con distintos `ImageFit`.
- `libro_con_indice.blood` — marcadores, enlaces, adjunto y numeración.

Cada ejemplo exporta una función `example_*` que recibe una ruta de salida y se
ejecuta en `src/facade_tests.blood` (validación con `gs`, `pdfinfo` y
`pdftotext` cuando están disponibles).

## Verificación

```bash
blood check
blood lint
blood test
python3 scripts/port_status.py --strict
```

Pruebas externas usadas por los tests de integración (se omiten si no existen):
`gs -sDEVICE=nullpage`, `pdfinfo`, `pdftotext`, `pdftoppm`.

### Rendimiento

La fachada delega en el núcleo y cachea fuentes por `Pdf`/`PdfPage`; no añade
dependencias ni copias de fuentes/encoders por página. El benchmark existente
del núcleo se puede ejecutar con:

```bash
bash bench/build_bench.sh /tmp/opencode/bpdf-bench
python3 bench/run_compare.py /tmp/opencode/bpdf-bench 100 3 7
```

El núcleo no fue modificado por la fachada, por lo que los escenarios del
benchmark conservan su rendimiento.

## Estructura

- `lib.blood` — API pública del núcleo portado (compatibilidad libharu).
- `src/facade_error.blood` — `PdfError` y conversión desde el núcleo.
- `src/facade_style.blood` — `Color`, `TextStyle`, `FontSpec`, `Metadata`,
  `PaperSize`, `Margins`, `ImageFit`, `EncryptionSpec`, specs y opciones.
- `src/facade_page.blood` — `PdfPage`, `PageId`, `ImageId`, texto, formas,
  paths, imágenes, enlaces, marcadores y estado.
- `src/facade.blood` — `Pdf`, ciclo de vida, metadatos, cifrado, PDF/A,
  adjuntos, guardado y serialización.
- `src/facade_layout.blood` — cabeceras/pies, reglas, cajas y `Table`.
- `src/facade_advanced.blood` — configuración avanzada, estado gráfico, imágenes,
  fuentes/encoders, cifrado, PDF/A, destinos, adjuntos, shading y helpers.
- `src/facade_annotations.blood` — todas las anotaciones con `AnnotationId`.
- `src/facade_u3d.blood` — JavaScript, U3D/PRC, vistas, nodos, mediciones y ExData.
- `src/facade_tests.blood` — pruebas de integración de la fachada.
- `src/facade*.blood` no modifica ni reemplaza los archivos del port original.
