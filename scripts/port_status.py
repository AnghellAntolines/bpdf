#!/usr/bin/env python3
"""Monitor autónomo de progreso de portado libharu -> bpdf (sin IA).

Uso:
  python3 scripts/port_status.py                # Resumen global + por fase + siguientes archivos
  python3 scripts/port_status.py --next 10      # Lista los próximos 10 archivos por portar
  python3 scripts/port_status.py --phase F1     # Filtra por fase (p. ej. F1, F2, F3, F4, F5, F6)
  python3 scripts/port_status.py --watch 2      # Monitor en vivo cada 2s (Ctrl+C para salir)
  python3 scripts/port_status.py --json         # Salida estructurada en JSON
"""

import argparse
import glob
import json
import os
import re
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
UPSTREAM = os.path.join(ROOT, "upstream", "libharu")
PROGRESS_MD = os.path.join(ROOT, "PORT_PROGRESS.md")

ROW_RE = re.compile(
    r"^\|\s*\[( |~|x|-)\]\s*\|\s*([^|]+?)\s*\|\s*`([^`]+)`\s*\|\s*(core|cjk|header)\s*\|\s*(\d+)\s*\|\s*`([^`]+)`\s*\|\s*([^|]*)\|$"
)


def count_lines(path: str) -> int:
    with open(path, "rb") as f:
        return sum(1 for _ in f)


def scan_workspace() -> dict:
    if not os.path.isdir(UPSTREAM):
        raise RuntimeError(f"No existe {UPSTREAM}")

    actual_files: dict[str, int] = {}
    for sub, pat in [("src", "*.c"), ("include", "*.h")]:
        for p in glob.glob(os.path.join(UPSTREAM, sub, pat)):
            rel = f"{sub}/{os.path.basename(p)}"
            actual_files[rel] = count_lines(p)

    entries = []
    tracked: set[str] = set()
    with open(PROGRESS_MD, "r", encoding="utf-8") as f:
        for line in f:
            m = ROW_RE.match(line.strip())
            if not m:
                continue
            status_char, phase, rel, kind, declared_lines, dest, notes = m.groups()
            status = f"[{status_char}]"
            lines = actual_files.get(rel, int(declared_lines))
            tracked.add(rel)
            entries.append(
                {
                    "status": status,
                    "phase": phase.strip(),
                    "file": rel,
                    "kind": kind,
                    "lines": lines,
                    "dest": dest.strip(),
                    "notes": notes.strip(),
                }
            )

    blood_files = [
        p
        for p in glob.glob(os.path.join(ROOT, "**", "*.blood"), recursive=True)
        if f"{os.sep}.blood{os.sep}" not in p and f"{os.sep}upstream{os.sep}" not in p
    ]
    blood_lines = sum(count_lines(p) for p in blood_files)

    return {
        "entries": entries,
        "missing_from_tracker": sorted(set(actual_files) - tracked),
        "extra_in_tracker": sorted(tracked - set(actual_files)),
        "blood_file_count": len(blood_files),
        "blood_lines": blood_lines,
    }


def compute_bucket(entries: list[dict], predicate) -> dict:
    total = done = wip = rem = 0
    files_done = files_total = 0
    for e in entries:
        if not predicate(e):
            continue
        files_total += 1
        total += e["lines"]
        if e["status"] in ("[x]", "[-]"):
            done += e["lines"]
            files_done += 1
        elif e["status"] == "[~]":
            wip += e["lines"]
        else:
            rem += e["lines"]
    pct = (done / total * 100.0) if total else 0.0
    return {
        "files_done": files_done,
        "files_total": files_total,
        "total": total,
        "done": done,
        "wip": wip,
        "remaining": rem,
        "pct": round(pct, 2),
    }


def progress_bar(pct: float, width: int = 20) -> str:
    filled = int(round(pct / 100.0 * width))
    return "[" + "#" * filled + "-" * (width - filled) + "]"


def print_report(data: dict, next_n: int, phase_filter: str | None) -> None:
    entries = data["entries"]
    if data["missing_from_tracker"] or data["extra_in_tracker"]:
        print(f"ADVERTENCIA: faltan en PORT_PROGRESS.md: {data['missing_from_tracker']}")
        print(f"ADVERTENCIA: sobran en PORT_PROGRESS.md: {data['extra_in_tracker']}")

    print("=== Monitor de Portado libharu -> bpdf ===")
    buckets = [
        ("Core C (sin CJK)", lambda e: e["kind"] == "core"),
        ("Headers (.h)", lambda e: e["kind"] == "header"),
        ("Core + Headers", lambda e: e["kind"] in ("core", "header")),
        ("Tablas CJK", lambda e: e["kind"] == "cjk"),
        ("TOTAL libharu", lambda _e: True),
    ]
    for label, pred in buckets:
        b = compute_bucket(entries, pred)
        print(
            f"{label:<18} {progress_bar(b['pct'])} {b['pct']:6.2f}% | "
            f"Portado: {b['done']:6d} | Faltan: {b['remaining']:6d} | "
            f"Archivos: {b['files_done']}/{b['files_total']}"
        )

    print("\n--- Por fase ---")
    phases: list[str] = []
    for e in entries:
        if e["phase"] not in phases:
            phases.append(e["phase"])
    for ph in phases:
        if phase_filter and phase_filter.lower() not in ph.lower():
            continue
        b = compute_bucket(entries, lambda e, p=ph: e["phase"] == p)
        print(
            f"{ph:<15} {progress_bar(b['pct'], 14)} {b['pct']:6.2f}% | "
            f"Portado: {b['done']:6d}/{b['total']:<6d} | Faltan: {b['remaining']:6d} | "
            f"({b['files_done']}/{b['files_total']} archivos)"
        )

    pending = [
        e
        for e in entries
        if e["status"] in ("[ ]", "[~]")
        and (not phase_filter or phase_filter.lower() in e["phase"].lower())
    ]
    if next_n > 0:
        print(f"\n--- Próximos {min(next_n, len(pending))} archivos por portar ---")
        for e in pending[:next_n]:
            print(
                f"  {e['status']} {e['phase']:<13} {e['file']:<32} "
                f"({e['lines']:4d} L) -> {e['dest']}"
            )

    print(
        f"\nCódigo Blood actual: {data['blood_file_count']} archivos, "
        f"{data['blood_lines']} líneas"
    )


def watch_loop(interval: float, next_n: int, phase_filter: str | None) -> int:
    last_sig = None
    try:
        while True:
            data = scan_workspace()
            sig = (
                os.path.getmtime(PROGRESS_MD),
                data["blood_file_count"],
                data["blood_lines"],
            )
            if sig != last_sig:
                os.system("clear")
                print(f"[Monitor activo cada {interval:g}s | Ctrl+C para salir]\n")
                print_report(data, next_n, phase_filter)
                last_sig = sig
            time.sleep(interval)
    except KeyboardInterrupt:
        print("\nMonitor detenido.")
        return 0


def main() -> int:
    parser = argparse.ArgumentParser(description="Monitor de portado libharu -> bpdf")
    parser.add_argument("--next", type=int, default=5, help="Cantidad de próximos archivos a mostrar (default: 5)")
    parser.add_argument("--phase", type=str, default=None, help="Filtrar por nombre de fase (ej. F1, F2, F3, F4, F5, F6)")
    parser.add_argument("--watch", type=float, default=0.0, help="Intervalo en segundos para modo monitor continuo")
    parser.add_argument("--json", action="store_true", help="Imprime resumen en JSON")
    parser.add_argument("--strict", action="store_true", help="Falla con código 1 si hay desfase con upstream")
    args = parser.parse_args()

    if args.watch > 0:
        return watch_loop(args.watch, args.next, args.phase)

    data = scan_workspace()
    if args.json:
        out = {
            "core": compute_bucket(data["entries"], lambda e: e["kind"] == "core"),
            "headers": compute_bucket(data["entries"], lambda e: e["kind"] == "header"),
            "core_and_headers": compute_bucket(data["entries"], lambda e: e["kind"] in ("core", "header")),
            "cjk": compute_bucket(data["entries"], lambda e: e["kind"] == "cjk"),
            "total": compute_bucket(data["entries"], lambda _e: True),
            "blood_file_count": data["blood_file_count"],
            "blood_lines": data["blood_lines"],
            "missing_from_tracker": data["missing_from_tracker"],
            "extra_in_tracker": data["extra_in_tracker"],
        }
        print(json.dumps(out, indent=2, ensure_ascii=False))
    else:
        print_report(data, args.next, args.phase)

    if args.strict and (data["missing_from_tracker"] or data["extra_in_tracker"]):
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
