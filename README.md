# wz — a route codec built for the Weissman score

`wz` takes a cheap look at the start of a file (byte entropy, delta entropy, text share, x86 call density, context
gain, size). That gives an 8-bit situation, and a **ROUTE law** maps it to one of 32 routes:
filter (none / x86 E8 call addresses / byte delta-2 / delta-4) × back end (zstd --fast=3, -1, -3, --fast=7; libbsc ST6, ST4, BWT; store).

Every decision is a small integer law in `src/wz_laws*.h`. The laws are machine-authored by integer program synthesis,
and each one is proven equal to its spec on its whole domain (`proofs/`; IN24 and NEG cover all 2^32 inputs).
The E8 filter is a rotation of [-off, 2^24), so it is a bijection and always reversible.

Two builds:
- `wz`: ROUTE fitted for W = (r / r_zstd-3) · ln T_zstd-3 / ln T (T = compress ms). It is tuned on Silesia + enwik8.
- `wza`: ROUTE fitted for the AITDCC formula, W = (R / R_gzip) · ln(T_gzip + 1) / ln(T + 1), where T = compress + decompress seconds summed over the files. It was fitted on the training files A–H only.

```
./build.sh                      # clones libbsc, links zstd statically when it can, runs the proofs
./wza c in out ; ./wza d out back
```

## AITDCC 2026 files (independent evaluation, not official AITDCC results; Apple M-series laptop)

Same harness for every row: CLI wall time, median of 3, compress + decompress. gzip = 1.

| | test files I–P (never used for fitting) | all 16 files |
|---|---|---|
| zstd -3 | 4.70 | 4.10 |
| zstd -1 | 5.98 | 4.90 |
| plain copy | 6.74 | 5.31 |
| wz | 6.13 | 5.59 |
| **wza** | **7.37** | **6.11** |

Every round trip was exact. wza files are about 4% larger than zstd -1's. It wins on time, which this formula rewards most.
In fact, plainly copying the files also beats zstd -1 under this formula, because process start-up dominates T.
Timing noise between runs is about 10–15%.

## Silesia + enwik8 (wz, zstd -3 = 1, per-file Weissman; these files were used to fit wz)

x-ray 1.62, sao 1.48, webster 1.41, nci 1.37, enwik8 1.29, mr 1.28, dickens 1.19, ooffice 1.10, osdb 1.07, xml 1.02,
reymont 1.00, samba 0.99, mozilla 0.98. Geo-mean is 1.20; the best single zstd level per file gives 1.08.

On six local held-out files (wiki text, logs, chat JSONL, a dictionary, fonts, binaries), the geo-mean is 1.12 vs zstd -3.
wz lost on binaries (0.98). Picking the best zstd level per file would score 1.17.

## License
MIT. Uses libbsc (Apache-2.0) and zstd (BSD).
