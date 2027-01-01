#!/usr/bin/env bash
# Compila los dos ejecutables de referencia (benchmark):
#   $WORK/libharu_bench : C + libharu original (Release -O3)
#   $WORK/bpdf_bench    : Blood + bpdf (release --opt 3)
# Uso: bash bench/build_bench.sh [DIR_TRABAJO]
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
WORK="${1:-/tmp/opencode/bpdf-bench}"
BLOOD="${BLOOD:-}"
if [[ -z "$BLOOD" ]]; then
  if command -v blood >/dev/null 2>&1; then BLOOD="$(command -v blood)"; else BLOOD="$HOME/.blood/bin/blood"; fi
fi

mkdir -p "$WORK"

echo "[1/4] Building upstream libharu (Release -O3) in $WORK/lh-build ..."
cmake -S "$ROOT/upstream/libharu" -B "$WORK/lh-build" \
  -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF >/dev/null
cmake --build "$WORK/lh-build" -j"$(nproc)" >/dev/null

echo "[2/4] Building C/libharu benchmark ..."
gcc -O3 -DNDEBUG \
  -I"$WORK/lh-build/include" -I"$ROOT/upstream/libharu/include" \
  "$ROOT/bench/libharu_bench.c" "$WORK/lh-build/src/libhpdf.a" \
  -lz -lpng -lm -o "$WORK/libharu_bench"

echo "[3/4] Staging bpdf sources for Blood build ..."
rm -rf "$WORK/stage"
mkdir -p "$WORK/stage"
cp "$ROOT/package.blood" "$ROOT/package.lock" "$ROOT/lib.blood" "$WORK/stage/"
cp -r "$ROOT/src" "$WORK/stage/"
cp "$ROOT/bench/bpdf_bench_main.blood.in" "$WORK/stage/src/zz_bench_main.blood"

echo "[4/4] Building Blood/bpdf benchmark (release, --opt 3) ..."
(cd "$WORK/stage" && "$BLOOD" build bpdf.main --release --opt 3 -o "$WORK/bpdf_bench" >/dev/null)

echo "Built:"
ls -l "$WORK/libharu_bench" "$WORK/bpdf_bench"
echo
echo "Examples:"
echo "  $WORK/libharu_bench /tmp/out_libharu.pdf 100 5 0 cjk"
echo "  $WORK/bpdf_bench    /tmp/out_blood.pdf   100 5 0 cjk"
echo "  python3 $ROOT/bench/run_compare.py $WORK 100 3 7"
