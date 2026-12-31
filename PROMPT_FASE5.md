# Prompt de ejecución — Fase 5 (`F5-ExtrasPDF`) de `bpdf`

Trabajas en `/mnt/datos-ntfs/Proyectos/bpdf`, un paquete Blood puro que porta `upstream/libharu` a Blood sin dependencias externas. Las Fases 1 (`F1-Núcleo`), 2 (`F2-Documento`), 3 (`F3-Fuentes`) y 4 (`F4-Imágenes`) ya están implementadas, auditadas y verificadas (72 pruebas pasando); ahora debes completar **solo la Fase 5 (`F5-ExtrasPDF`)**.

## Objetivo único

Completar **solo la Fase 5 (`F5-ExtrasPDF`)** del plan: **6.238 líneas** repartidas en **23 filas** de `PORT_PROGRESS.md` (12 `.c` + 11 `.h`). Los totales deben coincidir con `python3 scripts/port_status.py --phase F5`.

- `.c` (5.458 L):
  - `src/hpdf_destination.c` (344 L) -> `src/destination.blood`
  - `src/hpdf_outline.c` (330 L) -> `src/outline.blood`
  - `src/hpdf_annotation.c` (1.225 L) -> `src/annotation.blood`
  - `src/hpdf_page_label.c` (77 L) -> `src/page_label.blood`
  - `src/hpdf_namedict.c` (402 L) -> `src/namedict.blood`
  - `src/hpdf_shading.c` (233 L) -> `src/shading.blood`
  - `src/hpdf_exdata.c` (69 L) -> `src/exdata.blood`
  - `src/hpdf_pdfa.c` (510 L) -> `src/pdfa.blood`
  - `src/hpdf_encrypt.c` (635 L) -> `src/encrypt.blood`
  - `src/hpdf_encryptdict.c` (239 L) -> `src/encrypt.blood`
  - `src/hpdf_3dmeasure.c` (235 L) -> `src/u3d.blood`
  - `src/hpdf_u3d.c` (1.159 L) -> `src/u3d.blood`
- `.h` (780 L):
  - `include/hpdf_encrypt.h` (157 L) -> `src/encrypt.blood`
  - `include/hpdf_annotation.h` (102 L) -> `src/annotation.blood`
  - `include/hpdf_namedict.h` (80 L) -> `src/namedict.blood`
  - `include/hpdf_outline.h` (77 L) -> `src/outline.blood`
  - `include/hpdf_encryptdict.h` (69 L) -> `src/encrypt.blood`
  - `include/hpdf_u3d.h` (61 L) -> `src/u3d.blood`
  - `include/hpdf_3dmeasure.h` (57 L) -> `src/u3d.blood`
  - `include/hpdf_pdfa.h` (54 L) -> `src/pdfa.blood`
  - `include/hpdf_destination.h` (44 L) -> `src/destination.blood`
  - `include/hpdf_exdata.h` (41 L) -> `src/exdata.blood`
  - `include/hpdf_page_label.h` (38 L) -> `src/page_label.blood`

Al terminar:

- El monitor debe mostrar `F5-ExtrasPDF` al **100,00%** (`6238/6238`, `23/23 archivos`) **solo si realmente está portado y probado**.
- Las 23 filas de F5 deben quedar en `[x]` (o `[~]` con explicación exacta si algo queda a medias; ver regla de honestidad abajo).
- `python3 scripts/port_status.py --strict` debe terminar con código 0.
- `blood check`, `blood lint` y `blood test` deben pasar con código 0 y las **72 pruebas actuales** de F1–F4 deben seguir pasando.
- Debe existir un test de **Hito 5** que genere PDFs reales con extras F5 (anotaciones/enlaces, outline, destinos, page labels, shading, archivo adjunto, PDF/A y cifrado; U3D si hay fixture o sintético) y los valide estructuralmente y, si están disponibles, con `pdfinfo`/`gs`/`pdftotext`/`qpdf` y sin dejar archivos temporales en el repositorio.
- La API pública de `include/hpdf.h` para extras F5 debe quedar realmente expuesta en `lib.blood` (no solo métodos internos), manteniendo intactas las firmas públicas F1–F4.

## Antes de tocar nada: leer y verificar

1. Lee completos `AGENTS.md`, `PLAN.md`, `PORT_PROGRESS.md` (incluidas las secciones **“Decisiones y limitaciones documentadas de F1/F2/F3/F4”**), `PROMPT_FASE1.md`, `PROMPT_FASE2.md`, `PROMPT_FASE3.md`, `PROMPT_FASE4.md` y los módulos Blood existentes en `src/` y `lib.blood`.
2. Localiza el binario de Blood: `command -v blood`; si no está en el `PATH` de tu shell, usa `$HOME/.blood/bin/blood`. Ejecuta `blood --version` y `blood guide`. Si no existe, **detente y repórtalo**; no inventes ni simules verificaciones.
3. Ejecuta:
   - `python3 scripts/port_status.py --phase F5` → debe mostrar el estado inicial `0/6238` y `(0/23 archivos)`.
   - `python3 scripts/port_status.py --strict` → debe salir con código 0.
   - `blood check && blood lint && blood test` → deben pasar las **72 pruebas actuales** de F1+F2+F3+F4 antes de empezar.
4. Revisa los fuentes upstream de F5 en `upstream/libharu/src/` e `include/` (solo lectura), los demos `upstream/libharu/demo/{encryption.c,permission.c,link_annotation.c,text_annotation.c,outline_demo.c,pdf_a_conformance.c,attach.c,slide_show_demo.c,ext_gstate_demo.c,arc_demo.c}` y el asset `upstream/libharu/demo/pdf_a/device_rgb.icc` (solo lectura), y consulta la sintaxis/API real de Blood con `blood guide std`, `blood map --sig 'std.*<clave>*'` y `blood show --docs <símbolo>` cuando dudes. No adivines firmas.

## Estado de partida de F1–F4 (importante)

- **F1** aporta `error.blood`, `types.blood`, `consts.blood`, `utils.blood`, `streams.blood`, `objects.blood`, `xref.blood`.
  - `error.blood` ya contiene los códigos F5 (`DocEncryptDictNotFound`, `EncryptInvalidPassword`, `InvalidAnnotation`, `InvalidDestination`, `InvalidEncryptKeyLen`, `InvalidOutline`, `AnnotInvalidIcon`, `AnnotInvalidBorderStyle`, `InvalidShadingType`, etc.); verifica los que falten y añádelos con su código upstream sin romper los existentes.
  - `types.blood` ya define `DestinationType`, `AnnotType`, `AnnotFlgs`, `AnnotHighlightMode`, `AnnotIcon`, `AnnotIntent`, `LineAnnotEndingStyle`, `LineAnnotCapPosition`, `StampAnnotName`, `BSSubtype`, `EncryptMode`, `NameDictKey`, `AFRelationship`, `PageNumStyle`, `PageBoundary`, `ShadingType`, `ShadingEdgeFlag`, `Matrix3D`, `Point3D`; revisa si faltan estructuras F5 (p. ej. estilos de anotación, `OutputIntent`, etc.) y agrégalas sin romper las existentes.
  - `xref.blood` serializa objetos y tabla `xref`/`trailer`, pero el cifrado de strings/streams y `/ID`+`/Encrypt` en trailer quedó diferido a F5 (`HPDF_Encrypt` en `HPDF_Obj_Write`, `HPDF_Dict_Write`, `HPDF_Xref_WriteToStream`).
- **F2** aporta `catalog.blood`, `info.blood`, `gstate.blood`, `ext_gstate.blood`, `pages.blood`, `page_ops.blood`, `doc.blood` y la API pública en `lib.blood`.
  - `catalog.blood` ya expone hooks `/Names`, `/Outlines`, `/OpenAction`, `/PageLabels` y `/OutputIntents`/metadata pendientes de F5; úsalos al integrar Destination/Outline/NameDict/PageLabel/PDF-A.
  - `doc.blood` ya tiene `pdfa_type`, el ciclo de vida, `doc_id`, serialización en `xref` y campos para F5 diferidos: `SetPassword`/`SetPermission`/`SetEncryptionMode`, `CreateOutline`, `AttachFile`, `Shading_New`, `SetPDFAConformance`, `OutputIntent`/ICC (`HPDF_LoadIccProfileFromFile`, `HPDF_AddColorspaceFromProfile`, `HPDF_AppendOutputIntents`, `HPDF_AddPDFAXmpExtension`), aunque sus líneas C se contabilicen en `hpdf_doc.c` de F2.
  - `pages.blood` tiene `/Resources` con `fonts_res`, `xobjects_res`, `ext_gstates_res`, `shadings_res` y cajas/herencia; falta añadir `/Annots` y crear anotaciones/destinos/3D desde página, y `page_ops.blood` tiene `Page_SetShading` aceptando `ObjRef` como puente F2.
- **F3/F4** no deben romperse; los tests de fuentes/texto/UTF-8/Base14/TTF/Type1 y de imágenes/PNG/CCITT/XObjects deben seguir pasando.
- Puntos de integración F5 a completar de forma mínima e idiomática:
  - **Destinations/Outlines/PageLabels/NameDict/EmbeddedFiles**: crear objetos en `doc.xref`, registrar en `Catalog` (`/Outlines`, `/Names`, `/PageLabels`, `/OpenAction`) y resolver destinos de página (`Page` refs + coordenadas).
  - **Annotations**: añadir `annotations: Vec<...>` o registro equivalente en `Document`/`Page`/`xref`, escribir `/Annots` en la página, soportar todos los tipos/atributos/acciones/destinos/AP y validarlos como upstream.
  - **Shading**: crear shadings (`Shading.new`, tipos axial/radial/función/patrón soportados por upstream) en `doc.xref`, registrar recurso `/Shading` en página y `Page.set_shading` real validado (conservando el puente `set_shading_ref`/`page_set_shading_ref` de F2).
  - **Encryption**: portar MD5/ARC4 (RC4) de `hpdf_encrypt.c`/`hpdf_encryptdict.c` en Blood puro; integrar cifrado en la escritura de strings, streams y diccionario `/Encrypt`, trailer `/ID`, `/Encrypt` y permisos; `EncryptMode` R2/R3 y claves 40–128 bits múltiplos de 8; **no AES** (no está en libharu).
  - **PDF/A**: XMP metadata stream, OutputIntents con perfil ICC (`HPDF_ICC_LoadIccFromMem`/`HPDF_LoadIccProfileFromFile`), XMP extensions, `/ID` y ajuste de versión/catálogo; portar directo `hpdf_pdfa.c` y sus wrappers.
  - **U3D/3DMeasure/3D Annot**: streams `/Subtype /U3D`, `/3DD`, vistas 3D (`/3DV`, nodos, cámara, proyección, sección transversal, iluminación), JavaScript, medidas 3D (`/3DA`, `/3DD`), `ExData` (`/ExData`) y anotaciones 3D.
  - **lib.blood**: exponer la superficie pública F5 de `include/hpdf.h` + headers F5, con tests de API pública.

## Reglas obligatorias (no negociables)

- **Cero dependencias externas:** `package.blood` debe conservar `deps: []`. No toques `package.blood`/`package.lock`. Todo se implementa en Blood puro apoyado únicamente en `std` (`std.bytes`, `std.compress`, `std.sys.Fs`, `std.hash`/lo que exista verificado con `blood map --sig 'std.*'`, etc.). Si `std` no trae MD5/RC4, impleméntalos en `src/encrypt.blood` portando el código de `hpdf_encrypt.c`.
- **No toques `upstream/libharu/`** (solo lectura). Fuente de verdad del porte.
- **No implementes F6 ni F7.** No implementes tablas/fuentes CJK (`F6-CJK`) ni el lector/parser de PDFs existentes (`F7-Lector`, extensión propia) ni AES; no crees módulos falsos ni stubs que simulen funcionalidad.
  - Las imágenes inline `BI`/`ID`/`EI` y `sh`/`BI`/`BDC`/`MC` no implementados en upstream 2.4.6 se mantienen como no implementados y documentados.
- **Portado directo y transparente** desde los `.c`/`.h` de libharu, idiomático para Blood, priorizando `std.bytes.Bytes`, slices `[u8]`, `Vec<T>`, tipos `Copy` cuando aplique y cero copias innecesarias. Nada de capas opacas innecesarias.
- **Reglas de sintaxis Blood (v0.0.28)**: `pub`/`priv` explícitos; **no uses `let mut`** (los locales son mutables hasta ser prestados; escribe `let`); sin `;` final; `//` y `///` para comentarios (no `/* */`); `fails { Error }` para errores; `Vec` está en el preludio; `loop`, `for i in 0..n`, `if x is .Some(v)`; `get_view`/`get_cloned` en lugar de `get`; `?` para propagar fallos; para valores esperados con error usa `try expr`/`catch`. Antes de escribir un helper reutilizable, compruébalo en `std` con `blood map --sig 'std.*<clave>*'`.
- **Honestidad de estado (crítica, aprendida de las auditorías de F1–F4):**
  - No marques `[x]` sin pruebas reales de lo que se afirma.
  - Si algo queda parcial o diferido a otra fase, marca `[~]` o deja `[x]` **solo si** la nota de la fila y la sección de limitaciones lo explican con precisión.
  - No dejes la sección de pendientes vacía si hay capacidades de la fase sin portar.
  - Actualiza `PORT_PROGRESS.md` tras cada módulo, con notas concretas por fila y una sección de decisiones/limitaciones de F5 al final.
  - La API pública de `include/hpdf.h` debe quedar realmente expuesta (no solo métodos internos); revisa que no falten wrappers F5 como ocurrió en auditorías previas.
  - Usa `Decimal`/`f32` solo donde corresponda; no inventes validaciones que cambien la API pública sin justificarlo.
- **No modifiques** `scripts/port_status.py`, `PLAN.md`, `AGENTS.md`, `PROMPT_FASE1.md`..`PROMPT_FASE5.md` ni `upstream/` salvo que sea imprescindible; si detectas un error, repórtalo. No borres tests para “arreglar” fallos.

## API pública esperada de F5 (`include/hpdf.h` + headers F5)

Expón en `lib.blood` (con nombres idiomáticos Blood y manteniendo el estilo de los wrappers existentes; documenta cualquier adaptación de firma por ownership/slices), comprobando `include/hpdf.h` y los headers F5:

- **Cifrado**:
  - `set_password(doc, owner_password, user_password)`, `set_permission(doc, permission)`, `set_encryption_mode(doc, mode, key_len)` (`HPDF_SetPassword`, `HPDF_SetPermission`, `HPDF_SetEncryptionMode`), constantes `ENABLE_*` de permisos y `EncryptMode` (R2/R3).
- **PDF/A e ICC**:
  - `set_pdfa_conformance(doc, pdfa_type)` (`HPDF_SetPDFAConformance`), `add_pdfa_xmp_extension`, `append_output_intents`, `load_icc_profile_from_file(doc, filename, numcomponent)` (`HPDF_LoadIccProfileFromFile`), `add_colorspace_from_profile` (`HPDF_AddColorspaceFromProfile`), `generate_id` (`HPDF_PDFA_GenerateID`) y helpers internos de `hpdf_pdfa.c`.
- **Outlines y destinos**:
  - `create_outline(doc, parent, title, encoder)` (`HPDF_CreateOutline`), `outline_set_opened`, `outline_set_color`, `outline_set_destination`, `outline_set_action`, y getters `outline_get_first/last/prev/next/parent/opened` (`HPDF_Outline_*`).
  - `create_destination(page, destination_type, ...)` / setters `destination_set_xyz/fit/fit_h/fit_v/fit_r/fit_b/fit_bh/fit_bv`, `destination_validate` (`HPDF_Destination_*`, `HPDF_Page_CreateDestination`).
- **Anotaciones**:
  - `page_create_text_annot`, `free_text`, `line`, `link`, `uri_link`, `text_markup`/`highlight`/`underline`/`squiggly`/`strike_out`, `popup`, `stamp`, `projection`, `square`, `circle`, `widget`, `3d_annot`, `3d_annot_ex_data` (`HPDF_Page_Create*Annot`) y setters `annot_set_*` (rect, border, border_style, color, dash, flags, icon, intent, destination, action, highlight_mode, opacity, text, line ends/caps, stamp name, etc.) según `include/hpdf.h`/`hpdf_annotation.h`.
- **Page labels y NameDict/archivos adjuntos**:
  - `add_page_label`/`page_label_new` (`HPDF_AddPageLabel`, `HPDF_PageLabel_New`) con estilos/prefix/start; `attach_file(doc, file_name, source_path)` (`HPDF_AttachFile`), `NameDict`/`NameTree`/`EmbeddedFile` (`hpdf_namedict.h`).
- **Shading y ExData**:
  - `shading_new(doc, shading_type, colorspace, ...)` (`HPDF_Shading_New`) con funciones/coordenadas/extendido de upstream, `page_set_shading(page, shading)` (`HPDF_Page_SetShading`), `page_set_shading_ref` conservado; `exdata_new` (`HPDF_3DAnnotExData_New`).
- **U3D/3D**:
  - `load_u3d_from_file(doc, filename)`, `load_u3d_from_mem(doc, buffer)`, `create_javascript(doc, code)`, `load_js_from_file(doc, filename)`, `create_3d_view(doc, name)`, `u3d_add_3d_view`, `u3d_set_default_3d_view`, `u3d_add_on_instanciate`, `3d_view_*` (`create_node`, `add_node`, opacity/visibility/matrix, lighting, background, projection, camera, cross section), `3d_measure_*` (`hpdf_u3d.h`, `hpdf_3dmeasure.h`).
- **Tipos/errores**: `Annot`, `Outline`, `Destination`, `Shading`, `Encrypt`, `OutputIntent`/`U3D`/`JavaScript` (handles/registros en `Document`), errores F5 existentes en `src/error.blood` y constantes públicas faltantes.

> Nota: los callbacks C de libharu (p. ej. acciones, `before_write`/`after_write`, `write_fn` de anotaciones/destinos) no existen en Blood; modela explícitamente la serialización y resolución de referencias al escribir en `xref`, sin stubs ni callbacks opacos.

## Orden de trabajo recomendado para F5

Después de cada bloque ejecuta `blood check && blood lint && blood test` y actualiza `PORT_PROGRESS.md` (puedes usar `[~]` mientras trabajas y cambiar a `[x]` solo al pasar las pruebas).

### Bloque 1 — Destinos, Outlines, Page Labels y NameDict/Adjuntos

1. **`src/destination.blood`**: `Destination`, validación, setters por tipo (`XYZ`/`Fit`/`FitH`/`FitV`/`FitR`/`FitB`/`FitBH`/`FitBV`), escritura en `xref` y registro en página/catálogo.
2. **`src/outline.blood`**: `OutlineRoot`/`Outline`, árbol padre/hijos (`/First`/`/Last`/`/Next`/`/Prev`/`/Parent`), `Count`/`Opened`, color/flags, `/Dest`/`/A`, getters y tests.
3. **`src/page_label.blood`**: `PageLabel` (`/S`/`/P`/`/St`), integración con `Catalog.add_page_label` (`/PageLabels` `Nums`) y tests.
4. **`src/namedict.blood`**: `NameDict`/`NameTree`/`EmbeddedFile` (`/Names`, `/Kids`, `/Limits`, `/EmbeddedFiles`, `/EF`, `/F`, `/UF`, `/Desc`, `/AFRelationship`), `Document.attach_file` y tests con `MemFs`/`TempDir`.

### Bloque 2 — Anotaciones

5. **`src/annotation.blood`**: portar `hpdf_annotation.c` (tipos, flags, rect, colores, bordes/estilos, AP, acciones/destinos, URI, texto/markup/line/stamp/projection/square/circle/widget/3D/popup), `Annot`/`Page.annots`, escritura `/Annots` en la página, validación y setters. Tests sintéticos por tipo y verificación estructural.

### Bloque 3 — Shading y ExData

6. **`src/shading.blood`** + **`src/exdata.blood`**: portar `hpdf_shading.c` y `hpdf_exdata.c`; crear shadings/funciones en `xref`, registrar recurso `/Shading`, `Page.set_shading` validado (conservando `set_shading_ref`), `ExData` para anotaciones 3D.

### Bloque 4 — Cifrado y PDF/A

7. **`src/encrypt.blood`**: portar `hpdf_encrypt.c` + `hpdf_encryptdict.c` + headers: MD5, ARC4/RC4, padding de password, clave de 40..128 bits (R2/R3), O/U/P, valores por defecto, validación; integrar cifrado en `PdfObj.write`/`PdfDict.write`/streams y `/Encrypt` + `/ID` en `Document`/`Xref`/`Catalog`, sin cifrar el diccionario `/Encrypt`. Tests con vectores/known-answer y PDF cifrado validado con `pdfinfo -upw`/`-opw` y/o `qpdf`/gs si existen.
8. **`src/pdfa.blood`**: portar `hpdf_pdfa.c`: `SetPDFAConformance` (PDF/A-1a/1b, PDF/A-2a/2b/2u, PDF/A-3a/3b/3u según `PdfAType`), XMP metadata stream (`/Metadata`), XMP extension schemas, OutputIntents/ICC (`HPDF_ICC_LoadIccFromMem`, `HPDF_LoadIccProfileFromFile`, `HPDF_AddColorspaceFromProfile`, `HPDF_AppendOutputIntents`), generación de `/ID` y ajuste de versión; tests con `demo/pdf_a/device_rgb.icc`.

### Bloque 5 — U3D/3D y medidas

9. **`src/u3d.blood`**: portar `hpdf_u3d.c` + `hpdf_3dmeasure.c` + headers: `U3D` stream (`/Subtype /U3D`, `/Length`, `/VA`/`/DV`/`/Views`), `JavaScript`, `3DView` (nodos, cámara, proyección, iluminación, fondo, sección transversal), `3DMeasure` (`PD33DMeasure`/`3DC3DMeasure`), anotaciones 3D y `ExData`; tests con U3D mínimo sintético (cabecera U3D válida según parser upstream) y validación estructural.

### Bloque 6 — Integración final y Hito 5

10. **`src/doc.blood` / `src/pages.blood` / `src/page_ops.blood` / `lib.blood`**:
   - Cables `Document`: `SetPassword`/`SetPermission`/`SetEncryptionMode`, `CreateOutline`, `AttachFile`, `Shading_New`, `SetPDFAConformance`, `OutputIntent`/ICC, y campos/registros necesarios.
   - Cables `Page`/`page_ops`: `CreateDestination`, `Create*Annot`, `SetShading` validado, `/Annots`.
   - Expón toda la API pública F5 en `lib.blood` y añade tests de API pública.
11. **Hito 5** (test en módulos F5 o `lib.blood`, sin crear módulos F6/F7):
   - Generar un PDF válido (idealmente 2 páginas) con texto F3 e imagen F4, y extras F5: anotaciones variadas (link a destino, URI, texto, highlight, stamp, popup, circle, line), outline con jerarquía, destinos nombrados, page labels (romanos + decimales), shading (degradado axial/radial), archivo adjunto, PDF/A con ICC/XMP y versión de PDF cifrado con contraseña de usuario/propietario y permisos.
   - Validar estructuralmente: `%PDF-`, `/Annots`, `/Subtype /Link`, `/URI`, `/Outlines`, `/First`/`/Next`/`/Parent`, `/Dest`, `/PageLabels`/`/Nums`, `/Shading`, `/Function`, `/Names`/`/EmbeddedFiles`/`/EF`, `/Metadata`, `/OutputIntents`, `/ICCProfile`, `/Encrypt`, `/Filter /Standard`, `/O`, `/U`, `/P`, `/ID`, `/EncryptRef`, `xref`, `trailer`, `startxref` exacto y `%%EOF`.
   - Validación externa si está disponible: `pdfinfo` (páginas/tamaño/versión/Title y cifrado con `-upw`/`-opw`), `gs -q -dNOPAUSE -dBATCH -sDEVICE=nullpage` (exit 0, stderr vacío, si soporta el cifrado/PDF-A), `pdftotext` (texto F3 intacto), `pdfdetach -list` si existe (adjunto), `qpdf --check`/`--show-encryption` si existe, `pdftoppm` si existe. Usa `TempDir` con `provide { std.sys.Host }` y no dejes archivos temporales en el repositorio.

## Verificación final (obligatoria, en este orden)

Ejecuta y conserva la salida literal de:

1. `python3 scripts/port_status.py --strict` → código 0, sin advertencias de desfase.
2. `python3 scripts/port_status.py --phase F5` → `100.00% | Portado: 6238/6238 | (23/23 archivos)` (o el estado honesto con `[~]` si queda algo diferido y explicado).
3. `blood check`
4. `blood lint` → `0 lint findings`.
5. `BLOOD_NO_VERDICT_CACHE=1 blood test` → código 0, indicando tests ejecutados/pasados (no solo caché), con las 72 pruebas previas + las nuevas de F5 pasando.

## Informe final para auditoría

Al terminar entrega un informe breve y verificable con:

1. Archivos Blood creados/modificados y qué fuentes de libharu porta cada uno.
2. Filas de `PORT_PROGRESS.md` cambiadas y estado final de cada una, con notas de lo diferido si aplica.
3. Salida literal (o resumen fiel) de los 5 comandos de verificación con su código de salida y el número de tests ejecutados/pasados.
4. Resultado del Hito 5 y validación externa (`pdfinfo`/`gs`/`pdftotext`/`pdfdetach`/`qpdf`/`pdftoppm`) si se ejecutó.
5. Decisiones de diseño, desviaciones respecto a libharu y limitaciones encontradas (en especial cifrado RC4/MD5 propio, PDF/A/XMP/ICC y U3D sintético).
6. Cualquier pendiente o bloqueo, indicando el error exacto y por qué no se marcó `[x]`.
