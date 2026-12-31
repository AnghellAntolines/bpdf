# Prompt de optimización: superar a libharu C en todos los escenarios

Trabaja en el repositorio `bpdf` (Blood puro, `package.blood` con `deps: []`).
El port de `upstream/libharu` 2.4.6 está completo y la única API pública es la
fachada `src/facade*.blood`; el núcleo (`lib.blood`, `src/*.blood`,
`src/cjk/*.blood`) es privado y se conserva como backend interno.

## Objetivo

Optimizar el rendimiento hasta que `bpdf` **supere o iguale a libharu C en los
12 escenarios** del benchmark, sin romper ninguna característica ni prueba:

```bash
bash bench/build_bench.sh /tmp/opencode/bpdf-bench
python3 bench/run_compare.py /tmp/opencode/bpdf-bench 100 3 7
```

Escenarios: `cjk`, `latin`, `images`, `fonts`, `extras`, `encrypt`, cada uno con
`compress=0` y `compress=1`.

## Estado actual (referencia de partida)

El benchmark ya usa exclusivamente la API amigable (`Pdf`, `PdfPage`,
`TextStyle`, `FontSpec`). Últimos resultados (100 páginas, 3 reps, 5 runs):

- Ya más rápido o a la par: CJK (~2,9x/2,3x), imágenes (~1,14x/3,3x),
  fuentes (~1,12x/1,41x), cifrado comprimido (~1,3x), latín comprimido
  (~1,3x), extras comprimido (~2,5x).
- Pendientes de cerrar la brecha: `latin compress=0` (~0,87x) y, de forma
  marginal, `extras compress=0` (~0,95-1,0x).

Ya implementado en la fachada/núcleo (no revertir):
- Caché de fuentes por documento con tablas inversas Unicode→código para
  single-byte y CJK, y ruta directa para texto ASCII imprimible sin copia.
- Objeto de texto implícito reutilizado entre llamadas `p.text` consecutivas
  (`Page.implicit_text`) y cierre automático antes de operadores no-texto.
- Aplicación de estilo con comprobación directa de `GState` sin operadores
  redundantes.
- Fusión de ancho + escape + marcado de glifos en la ruta single-byte de
  `core_page_text_out_bytes`, y caminos ASCII rápidos para TrueType/UTF-8.
- `FontSpec.from_file_encoded` / `from_memory_encoded` para TTF en WinAnsi.

## Restricciones estrictas

1. `deps: []`: no añadir dependencias externas.
2. No exponer símbolos del núcleo: solo `src/facade*.blood` puede tener `pub`.
3. Mantener sintaxis/efectos de Blood 0.0.28; no cambiar firmas públicas de la
   fachada salvo añadidos compatibles.
4. Cero regresiones funcionales: preservar todas las capacidades del port,
   validaciones, errores `PdfError`, PDF/A, cifrado, CJK, 3D, imágenes, etc.
5. Puerta de calidad obligatoria antes de terminar:
   - `blood check`
   - `blood lint` (0 hallazgos)
   - `blood test` (todas las pruebas)
   - `python3 scripts/port_status.py --strict` (100 %)
   - `bash bench/build_bench.sh` y comparativa completa.

## Plan sugerido para cerrar la brecha restante

1. **Perfilar `p.text` en latín sin compresión.** El núcleo ya está a la par
   o por delante de libharu; la diferencia está en el coste por llamada de la
   fachada. Medir/desglosar: `font_registry_resolve`, escaneo ASCII imprimible,
   comprobaciones de estilo, `core_page_text_out_bytes` y `write_op`/`push_ftoa`.
2. **Eliminar trabajo repetido por llamada en la fachada.**
   - Sustituir el bucle de comprobación de ASCII imprimible por una
     comprobación vectorizada/`ByteSet` o cachear una firma de estilo/texto
     cuando aplique.
   - Cachear el estado de estilo aplicado por página con invalidación en los
     setters de color/espaciado/fuente/render/baseline y en `q`/`Q`.
   - Evitar `Result`/`unwrap_core` redundantes en la ruta caliente de `p.text`.
3. **Optimizar el núcleo en rutas calientes restantes.**
   - `write_escape_name`/`write_escape_text` con tablas/fast-path para nombres
     locales (`F1`, `F2`...) y texto sin escapes.
   - `push_ftoa` para coordenadas repetidas y enteros pequeños.
   - `core_page_set_font_and_size` puede cachear la última entrada de fuente
     de página y evitar búsquedas lineales cuando se repite la misma fuente.
   - Revisar `extras` sin compresión: coste de anotaciones URI/nota, destinos,
     bookmarks y `set_shading` por página; reducir copias/allocaciones.
4. **Medir siempre con el benchmark oficial** (intercalado, mediana) y
   comparar bytes generados; cualquier optimización debe mantener PDFs
   válidos (`gs`, `pdfinfo`, `pdftotext`, `pdftoppm`).
5. **Añadir pruebas de regresión** para cualquier optimización de estado
   implícito/caché (especialmente mezclar texto con formas, `q`/`Q`, imágenes,
   `begin_text`/`end_text`, guardados múltiples y fuentes CJK/TTF).

## Criterio de éxito

- Todos los escenarios con `speedup C/Blood >= 1.0` (idealmente holgado en los
  calientes) y sin aumentar de forma significativa el tamaño de los PDFs.
- `blood check`, `blood lint`, `blood test` y `port_status --strict` en verde.
- Ejemplos de `examples/*.blood` y validaciones externas (`gs`, `pdfinfo`,
  `pdftotext`) intactos.
