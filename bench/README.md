# Benchmark bpdf (Blood) vs libharu (C)

Genera los mismos PDFs con los dos motores y mide el tiempo interno de generación/serialización.

## Compilar

```bash
bash bench/build_bench.sh /tmp/opencode/bpdf-bench
```

Deja los ejecutables en `/tmp/opencode/bpdf-bench/`:

- `libharu_bench`: C + `upstream/libharu` (Release `-O3 -DNDEBUG`)
- `bpdf_bench`: Blood + `bpdf` (`blood build --release --opt 3`)

## Uso de cada ejecutable

```bash
/tmp/opencode/bpdf-bench/libharu_bench <salida.pdf> [paginas=50] [reps=1] [compress=1] [mode=cjk|latin]
/tmp/opencode/bpdf-bench/bpdf_bench    <salida.pdf> [paginas=50] [reps=1] [compress=1] [mode=cjk|latin]
```

Ejemplos:

```bash
/tmp/opencode/bpdf-bench/libharu_bench /tmp/out_libharu.pdf 100 1 0 cjk
/tmp/opencode/bpdf-bench/bpdf_bench    /tmp/out_blood.pdf   100 1 0 cjk
```

- `compress=0` desactiva compresión; `compress=1` usa `COMP_ALL`.
- `mode=cjk` dibuja JP (`MS-Mincho` + `90ms-RKSJ-H/V`), KR (`Batang` + `KSCms-UHC-H`), CNS (`SimSun` + `GBK-EUC-H`) y CNT (`MingLiU` + `ETen-B5-H`) en cada página.
- `mode=latin` dibuja 40 líneas/página con Helvetica/Times/Courier.
- `mode=images` carga 5 PNG (`pngsuite`), 2 JPEG (`images`) y 2 raw (`rawimage`) y dibuja las 9 imágenes en cada página.
- `mode=fonts` incrusta `PenguinAttack.ttf` y `a010013l.afm/.pfb` y dibuja 30 líneas/página alternando TTF y Type1.
- `mode=extras` crea por página: rectángulo relleno, shading tipo 4, destino, outline hijo, anotación URI y anotación de texto; además PageLabels y OpenAction.
- `mode=encrypt` igual que `latin` pero con RC4 R3 128 bits (`owner_bench` / `user_bench`).

## Comparación intercalada

```bash
python3 bench/run_compare.py /tmp/opencode/bpdf-bench 100 3 7
# solo algunos modos:
python3 bench/run_compare.py /tmp/opencode/bpdf-bench 100 3 7 images,fonts,extras,encrypt
```

Argumentos: `dir_ejecutables paginas reps_por_proceso runs_por_implementacion [modos]`.
