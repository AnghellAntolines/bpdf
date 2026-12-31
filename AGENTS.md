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
