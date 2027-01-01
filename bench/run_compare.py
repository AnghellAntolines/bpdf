#!/usr/bin/env python3
"""Ejecuta la comparativa intercalada de rendimiento entre `libharu` (C) y `bpdf` (Blood).

Uso:
    python3 bench/run_compare.py [DIR_BENCH] [paginas=100] [reps=3] [corridas=7] [modos]
"""
import subprocess, re, statistics, sys, os, random

bench_dir = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("BENCH_DIR", "/tmp/opencode/bpdf-bench")
repo_root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
impls = {
    "libharu": os.path.join(bench_dir, "libharu_bench"),
    "blood": os.path.join(bench_dir, "bpdf_bench"),
}
modes = ["cjk", "latin", "images", "fonts", "extras", "encrypt"]
if len(sys.argv) > 5:
    modes = [m for m in sys.argv[5].split(",") if m]
cases = [(m, c) for m in modes for c in (0, 1)]
pages = int(sys.argv[2]) if len(sys.argv) > 2 else 100
reps = int(sys.argv[3]) if len(sys.argv) > 3 else 3
runs = int(sys.argv[4]) if len(sys.argv) > 4 else 7

pat = re.compile(r"total_us=(\d+).*bytes=(\d+)")
print(f"pages={pages} reps={reps} runs={runs} (interleaved, median of runs)")
for mode, comp in cases:
    results = {"libharu": [], "blood": []}
    sizes = {}
    order = ["libharu", "blood"] * runs
    random.shuffle(order)
    for impl in order:
        out = os.path.join(bench_dir, f"bench_{impl}_{mode}_{comp}.pdf")
        cmd = [impls[impl], out, str(pages), str(reps), str(comp), mode]
        p = subprocess.run(cmd, capture_output=True, text=True, check=True, cwd=repo_root)
        m = pat.search(p.stdout)
        if not m:
            raise SystemExit("bad output: " + p.stdout + p.stderr)
        results[impl].append(int(m.group(1)))
        sizes[impl] = int(m.group(2))
    c = results["libharu"]; b = results["blood"]
    cm = statistics.median(c); bm = statistics.median(b)
    print(f"{mode:5s} compress={comp} | libharu {cm/1000:8.2f} ms [{min(c)/1000:.2f}-{max(c)/1000:.2f}] {sizes['libharu']:8d} B"
          f" | blood {bm/1000:8.2f} ms [{min(b)/1000:.2f}-{max(b)/1000:.2f}] {sizes['blood']:8d} B"
          f" | speedup C/Blood {cm/bm:.2f}x")
