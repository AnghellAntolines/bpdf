Este es un paquete en Blood (`package.blood` + archivos `.blood`).
Consulta `blood guide` para sintaxis y reglas del lenguaje, `blood guide std` para
firmas tipadas de la biblioteca estándar y `blood guide list` para ver todos los temas.
Ejecuta `blood check && blood lint && blood test` tras cada edición (ambos sincronizan el disco).

---

## REGLAS ESTRICTAS DEL PROYECTO (`bpdf`)

Estas reglas aplican a todas las contribuciones y modificaciones sobre este repositorio:

1. **Cero dependencias redundantes (independencia total):**
   - **NO** añadir dependencias externas que dupliquen lógica ya implementada en `upstream/libharu` (como `pdf`, `image`, etc.).
   - `package.blood` debe mantenerse sin dependencias externas (`deps: []`), apoyándose únicamente en la biblioteca estándar `std` de Blood (`std.bytes`, `Vec`, `std.compress`, `std.sys.Fs`, etc.).
   - Cualquier excepción requiere aprobación explícita del mantenedor antes de modificar `package.blood`.

2. **Portado directo desde `upstream/libharu` con máximo rendimiento y transparencia:**
   - Tomar como base directa el código fuente en `upstream/libharu/` y portarlo a Blood puro de forma limpia, fluida y transparente (sin capas de abstracción innecesarias ni envoltorios opacos).
   - Priorizar rendimiento: uso directo de `std.bytes.Bytes`, slices `[u8]`, buffers predimensionados, cero copias innecesarias y estructuras `Copy` / `Vec` idiomáticas de Blood.

3. **Verificación obligatoria antes de enviar cambios:**
   - Comprobar siempre al terminar con:
     - `blood check && blood lint && blood test`

4. **Fachada amigable como única API pública y núcleo privado:**
   - La fachada (`src/facade*.blood`) es la **única superficie pública** (`pub`) de `bpdf`; toda funcionalidad de alto nivel va en `src/facade*.blood`, delegando en el núcleo interno sin duplicar lógica pesada ni resucitar copias por página.
   - El código portado de `libharu` (`lib.blood`, `src/*.blood` que no son `facade*.blood` y `src/cjk/*.blood`) es **privado/interno (`priv`)** como backend exclusivo de la fachada: no exportar sus símbolos como `pub`, no exponer tipos del núcleo en firmas `pub` de la fachada y no añadir marcas `Deprecated:`/`DEPRECATED`. Conservar sus tests internos en verde.
   - La fachada `src/facade*.blood` debe cubrir todas las acciones (incluidas anotaciones, U3D/3D, cifrado, PDF/A, imágenes y configuración avanzada); añadir pruebas en `src/facade_tests.blood` y ejemplos compilables en `examples/`.
   - Toda la documentación del código (`///`, `//`) y guías debe mantenerse en español.
