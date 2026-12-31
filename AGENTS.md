This is a Blood package (`package.blood` + `.blood` files).
Run `blood guide` for syntax/laws, `blood guide std` for typed stdlib signatures, and `blood guide list` for all topics.
Run `blood check` and `blood test` after edits (both auto-sync disk).

---

## BLOQUEADOR / REGLAS ESTRICTAS DEL PROYECTO (`bpdf`)

Estas reglas aplican a **todas las interacciones futuras** sobre este repositorio:

1. **Cero dependencias redundantes (independencia total):**
   - **NO** añadir ni depender de paquetes externos que hagan el mismo trabajo (como `pdf`, `image`, etc.) cuando `upstream/libharu` ya implemente esa lógica o el manejo del formato/archivo en su código fuente.
   - `package.blood` debe mantenerse sin dependencias externas (`deps: []`), apoyándose únicamente en la biblioteca estándar `std` de Blood (`std.bytes`, `Vec`, `std.compress`, `std.sys.Fs`, etc.).
   - Cualquier excepción para usar un paquete externo por conveniencia (p. ej. gestión auxiliar de archivos) requiere aprobación explícita del usuario antes de modificar `package.blood`.

2. **Portado directo desde `upstream/libharu` con máximo rendimiento y transparencia:**
   - Tomar como base directa el código fuente en `upstream/libharu/` y portarlo a Blood puro de forma limpia, fluida y transparente (sin capas de abstracción innecesarias ni envoltorios opacos).
   - Priorizar rendimiento: uso directo de `std.bytes.Bytes`, slices `[u8]`, buffers predimensionados, cero copias innecesarias y estructuras `Copy` / `Vec` idiomáticas de Blood.

3. **Control estricto de líneas y verificación obligatoria:**
   - Actualizar el estado en `PORT_PROGRESS.md` (`[ ]`, `[~]`, `[x]`, `[-]`) tras cada módulo portado.
   - Verificar siempre al terminar con:
     - `python3 scripts/port_status.py --strict`
     - `blood check && blood lint && blood test`

4. **Fachada amigable como única API pública y núcleo privado:**
   - La fachada (`src/facade*.blood`) es la **única superficie pública** (`pub`) de `bpdf`; toda funcionalidad de alto nivel va en `src/facade*.blood`, delegando en el núcleo interno sin duplicar lógica pesada ni resucitar copias por página.
   - El código portado de `libharu` (`lib.blood`, `src/*.blood` que no son `facade*.blood` y `src/cjk/*.blood`) es **privado/interno (`priv`)** como backend exclusivo de la fachada: no exportar sus símbolos como `pub`, no exponer tipos del núcleo en firmas `pub` de la fachada y no añadir marcas `Deprecated:`/`DEPRECATED`. Conservar sus tests internos en verde.
   - La fachada `src/facade*.blood` debe cubrir todas las acciones (incluidas anotaciones, U3D/3D, cifrado, PDF/A, imágenes y configuración avanzada); añadir tests en `src/facade_tests.blood` y ejemplos compilables en `examples/`.

5. **Refactor de privatización (`PLAN_REFACTOR_NUCLEO.md`):**
   - Completado: el núcleo libharu es privado (`priv`) con puentes internos por archivo, sin marcas de deprecación y con la fachada como única API pública exportada.
