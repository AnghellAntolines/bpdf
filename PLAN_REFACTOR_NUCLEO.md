# Plan de refactor: retirar marcas de deprecación y hacer privado el núcleo libharu

**Estado:** pendiente — ejecutar en un prompt posterior.

**Objetivo:** dejar la fachada `src/facade*.blood` como **única superficie pública**
de `bpdf` y convertir todo el código portado de `libharu` en implementación
interna/privada, eliminando a la vez las marcas `/// Deprecated:` y las
cabeceras de deprecación añadidas actualmente.

---

## 1. Punto de partida (estado actual)

- La fachada cubre todas las acciones y está en:
  - `src/facade.blood`
  - `src/facade_page.blood`
  - `src/facade_style.blood`
  - `src/facade_error.blood`
  - `src/facade_layout.blood`
  - `src/facade_advanced.blood`
  - `src/facade_annotations.blood`
  - `src/facade_u3d.blood`
  - `src/facade_tests.blood`
- El núcleo de libharu está en `lib.blood`, `src/*.blood` (excepto
  `facade*.blood`) y `src/cjk/*.blood`.
- Sus 1 612 declaraciones públicas llevan `/// Deprecated: ...` y 47 archivos
  tienen cabecera de deprecación. Blood 0.0.28 no tiene atributo `@deprecated`;
  la marca es solo documental.
- Existen 111 pruebas en verde, incluidos los tests originales del núcleo y los
  de integración de la fachada.
- La fachada aún usa métodos y algunos tipos del núcleo. Las firmas públicas de
  la fachada exponen hoy estos tipos de valor del núcleo: `Rect`, `Point`,
  `Point3D`, `Matrix3D`, `TransMatrix` (y posiblemente alguno más que debe
  auditarse).

## 2. Restricciones de Blood relevantes

1. **`priv` en elementos de nivel superior** (struct, enum, const, free fn):
   - No se exporta fuera del paquete.
   - Es accesible por su nombre desde otros archivos del mismo namespace y
     paquete, por lo que la fachada puede seguir usando helpers internos.
2. **`priv fn Tipo.metodo`**: es privado **solo para su archivo**. Un método
   `priv` definido en `src/doc.blood` **no puede llamarse** desde
   `src/facade*.blood` ni desde otro archivo del núcleo.
3. No hay `@deprecated` en Blood 0.0.28.
4. Existe un benchmark que usa la API del núcleo directamente
   (`bench/bpdf_bench_main.blood.in`). Al privatizar el núcleo debe adaptarse
   para usar la fachada o un módulo interno permitido, sin romper
   `bench/build_bench.sh`.
5. `package.blood` debe seguir con `deps: []`.

## 3. Superficie pública deseada

Solo deben ser `pub` (exportados) los elementos de la fachada, por ejemplo:

- `Pdf`, `PdfPage`, `PageId`, `ImageId`, `AnnotationId`, `DestinationId`,
  `ShadingId`, `AttachmentId`, `IccProfileId`, `OutputIntentId`,
  `JavaScriptId`, `U3dId`, `View3dId`, `Measure3dId`, `ExDataId`, `StreamId`,
  `XObjectId`.
- `PdfError`.
- `Color`, `TextStyle`, `FontSpec`, `TextAlign`, `RenderMode`, `PaperSize`,
  `PageOrientation`, `Margins`, `Metadata`, `PdfDate`, `ImageFit`,
  `ImageFormat`, `RawColorSpace`, `Compression`, `EncryptionSpec`,
  `EncryptionMode`, `Permissions`, `PdfAConformance`, `OutlineSpec`,
  `LinkSpec`, `Table`, `TableColumn`, `ShapeStyle`, `PdfPath`, `PathOp`,
  `TextRun`, y los enums/structs de opciones avanzadas.
- Tipos geométricos que aparecen en firmas públicas: **deben quedar como
  tipos públicos de la fachada** (`Rect`, `Point`, `Point3D`, `Matrix3D`,
  `TransMatrix`), bien moviéndolos a un `src/facade_geometry.blood` o
  manteniéndolos en un archivo público propio y ajustando `src/types.blood`
  para que no los duplique. No deben quedar expuestos accidentalmente tipos
  internos como `Document`, `Page`, `Font`, `Image`, `PdfDict`, `PdfArray`,
  `ObjRef`, `Encoder`, `Shading`, `Annotation`, `U3D`, `View3D`, etc.

## 4. Estrategia de refactor recomendada

### Paso 0 — Inventario automático
- Script que liste:
  - todas las declaraciones `pub` del núcleo;
  - todas las llamadas desde `facade*.blood`, `examples/` y tests a métodos del
    núcleo;
  - todas las firmas públicas de la fachada que mencionan tipos del núcleo.

### Paso 1 — Resolver fugas de tipos internos en la fachada
- Auditar `pub fn` de `facade*.blood` y `examples/`.
- Si `Rect`, `Point`, `Point3D`, `Matrix3D`, `TransMatrix` deben seguir en la
  API pública, moverlos/declararlos como tipos de fachada públicos (sin marcas
  de deprecación) y hacer que el núcleo los use.
- Cualquier otro tipo del núcleo en firmas públicas debe sustituirse por un
  tipo de fachada o por un handle opaco.

### Paso 2 — Hacer privados los elementos de nivel superior del núcleo
- Cambiar `pub` por `priv` en structs, enums, consts y free fns de:
  - `lib.blood`
  - `src/*.blood` (salvo `facade*.blood` y tipos geométricos públicos)
  - `src/cjk/*.blood`
- Verificar que el namespace `bpdf` sigue resolviendo entre archivos.
- Eliminar o privatizar los wrappers públicos de `lib.blood` que no usa la
  fachada; los tests del núcleo pueden llamar free fns `priv` del mismo
  paquete/namespace.

### Paso 3 — Resolver los métodos `pub fn Tipo.metodo`
Como `priv fn Tipo.metodo` es file-local, elegir una de estas dos vías (la
primera es normalmente más rápida y segura):

**Vía A recomendada — bridges internos por archivo**
- Para cada método del núcleo usado desde otro archivo, crear en el **mismo
  archivo** que lo define un free fn `priv` puente, por ejemplo:
  - En `src/doc.blood`:
    - `priv fn Document.get_font` -> `priv fn doc_get_font(mut d: Document, ...) -> Font fails { Error } { d.get_font(...)? }`
  - En `src/pages.blood`:
    - `pub fn Page.set_width` -> `priv fn page_set_width(mut p: Page, ...)`
- Cambiar los métodos del núcleo a `priv fn Tipo.metodo` (file-local).
- Actualizar las llamadas de `facade*.blood` y de otros archivos del núcleo
  para usar los puentes `priv` (son accesibles en todo el paquete/namespace).
- Actualizar los tests heredados que llaman métodos de otro archivo para usar
  los mismos puentes o mover la llamada a un helper del archivo del método.

**Vía B — convertir métodos a free fns package-private**
- Renombrar mecánicamente `pub fn Tipo.metodo(...)` a
  `priv fn tipo_metodo(...)` y actualizar todos los call sites de `.metodo()`.
- Es más invasiva y propensa a errores en operadores encadenados y métodos
  sobre campos (`doc.pages_tree.pages[i].set_...`), pero deja un modelo
  uniforme sin métodos públicos ni puentes.

### Paso 4 — Eliminar las marcas de deprecación
- Borrar de todos los archivos del núcleo:
  - las líneas `/// Deprecated: API legada del port de libharu; ...`
  - las 4 líneas de cabecera `// DEPRECATED (legacy libharu port): ...`
- Una vez que el núcleo sea `priv`, ya no hay API pública “deprecada” que
  documentar; los doc comments normales pueden quedarse o limpiarse.

### Paso 5 — Tests, ejemplos, bench y docs
- Mantener los 111 tests en verde; adaptar imports/llamadas de los tests del
  núcleo a helpers `priv` o moverlos al archivo correspondiente.
- Añadir/ajustar un test que verifique que la fachada no expone tipos internos
  en sus firmas (revisión de `blood show`/`blood map` o auditoría de fuentes).
- Adaptar `bench/bpdf_bench_main.blood.in`:
  - opción 1: medir la fachada;
  - opción 2: usar un archivo interno `priv` del paquete compilado en el mismo
    staging.
- Actualizar `README.md`:
  - quitar la sección de “API del núcleo deprecada”;
  - documentar que la única API pública es la fachada;
  - actualizar la tabla de equivalencias o retirar la columna de núcleo si ya
    no es pública.
- Actualizar `AGENTS.md`: eliminar la regla de deprecación y dejar la regla de
  núcleo privado como backend interno exclusivo de la fachada.
- Este archivo (`PLAN_REFACTOR_NUCLEO.md`) puede marcarse como completado o
  eliminarse al terminar.

## 5. Criterios de aceptación

1. `blood check`, `blood lint` (0 hallazgos) y `blood test` (todos los tests)
   en verde.
2. `python3 scripts/port_status.py --strict` sigue en 100 %.
3. `examples/*.blood` siguen compilando y generando PDFs válidos.
4. `bench/build_bench.sh` compila y el benchmark funciona.
5. `grep`/`blood map` confirma que:
   - no hay declaraciones `pub` del núcleo libharu exportadas;
   - no quedan comentarios `Deprecated:` ni cabeceras `DEPRECATED` en el
     núcleo;
   - la fachada sigue exportando los handles y tipos públicos documentados.
6. Los tests de fachada, validaciones externas (`gs`, `pdfinfo`, `pdftotext`) y
   ejemplos siguen pasando sin cambios de comportamiento.

## 6. Riesgos y mitigaciones

- **Métodos privados file-local en Blood:** no convertir a `priv` sin crear el
  puente o mover el código; validar con `blood check` por archivo.
- **Fugas de tipos:** cualquier tipo del núcleo en una firma `pub` de la
  fachada impedirá compilar al privatizarlo; auditar antes del cambio masivo.
- **Tests del núcleo en `lib.blood`:** usan la API libre y métodos de otros
  archivos; adaptarlos a puentes `priv` o moverlos.
- **CJK (`src/cjk/*.blood`):** contiene métodos y tests masivos; aplicar la
  transformación con script y comprobar `blood check` tras cada grupo.
- **Benchmark:** su código de staging copia `src/` y añade
  `zz_bench_main.blood`; adaptarlo antes de cerrar.
- **No eliminar el código todavía:** el objetivo es privatizarlo y quitar
  marcas de deprecación, no borrar la implementación del port.
