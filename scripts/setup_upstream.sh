#!/usr/bin/env bash
# Descarga el código fuente y los archivos de demostración de libharu 2.4.6 en
# `upstream/libharu` (requerido únicamente para ejecutar la suite completa de
# pruebas y la comparativa de rendimiento; no hace falta para usar `bpdf` como librería).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DEST="$ROOT/upstream/libharu"

if [[ -d "$DEST/.git" ]] || [[ -f "$DEST/LICENSE" ]]; then
  echo "upstream/libharu ya existe en $DEST"
  exit 0
fi

mkdir -p "$ROOT/upstream"
git clone --depth 1 --branch v2.4.6 https://github.com/libharu/libharu.git "$DEST"
echo "Listo: libharu v2.4.6 clonado en $DEST"
