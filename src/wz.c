/* wz.c -- route codec. A cheap probe of the first 256 KB (and the size) gives an 8-bit situation; the ROUTE law maps it to
 * one of 32 routes = (filter << 3) | back end; filter (none, E8 call addresses, byte delta 2, byte delta 4) x back end (zstd --fast=3, zstd -1,
 * zstd -3, bsc ST6, bsc ST4, bsc BWT, store, zstd --fast=7). Every decision is a law in wz_laws.h.
 *   wz c IN OUT [route]   compress (route forced if given)       wz d IN OUT   decompress       wz f IN   probe  */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <zstd.h>
#include "libbsc/libbsc.h"
#ifndef PROBE_KB
#define PROBE_KB 256
#endif
#ifdef AIT
#include "wz_laws_ait.h"
#else
#include "wz_laws.h"
#endif
#define MB (1 << 20)
static uint8_t *readf(const char *p, size_t *n) {
    FILE *f = fopen(p, "rb"); if (!f) { perror(p); exit(1); }
    fseek(f, 0, SEEK_END); *n = ftell(f); fseek(f, 0, SEEK_SET);
    uint8_t *b = malloc(*n + 1); if (*n && fread(b, 1, *n, f) != *n) { perror(p); exit(1); } fclose(f); return b;
}
static void writef(const char *p, const uint8_t *a, size_t na, const uint8_t *b, size_t nb) {
    FILE *f = fopen(p, "wb"); if (!f) { perror(p); exit(1); } fwrite(a, 1, na, f); if (nb) fwrite(b, 1, nb, f); fclose(f);
}
/* E8 filter: rotation of [-off, 2^24) by off, off = (pos+5) mod 2^24. A bijection, so always reversible. */
static void e8(uint8_t *b, size_t n, int enc) {
    for (size_t i = 0; i + 5 <= n; ) {
        if (!L_CALL(b[i])) { i++; continue; }
        int32_t x = (int32_t)(b[i+1] | b[i+2] << 8 | b[i+3] << 16 | (uint32_t)b[i+4] << 24), off = (int32_t)((i + 5) & 0xFFFFFF), y = x;
        if (enc) { int32_t t = (int32_t)((uint32_t)x + (uint32_t)off); if (L_IN24(t)) y = t; else if (L_IN24(x)) y = (int32_t)((uint32_t)x - 0x1000000u); }
        else { if (L_IN24(x)) y = (int32_t)((uint32_t)x - (uint32_t)off); else if (L_NEG(x) & L_IN24((int32_t)((uint32_t)x + (uint32_t)off))) y = (int32_t)((uint32_t)x + 0x1000000u); }
        b[i+1] = y; b[i+2] = y >> 8; b[i+3] = y >> 16; b[i+4] = (uint32_t)y >> 24; i += 5;
    }
}
static void delta(uint8_t *b, size_t n, int k, int enc) {
    if (enc) for (size_t i = n; i-- > (size_t)k; ) b[i] -= b[i-k];
    else for (size_t i = k; i < n; i++) b[i] += b[i-k];
}
static void filt(uint8_t *b, size_t n, int f, int enc) { if (f == 1) e8(b, n, enc); else if (f == 2) delta(b, n, 2, enc); else if (f == 3) delta(b, n, 4, enc); }
/* probe: entropies in 1/16 bit, on the first 256 KB; plus one size bit */
static int ent16(const uint32_t *h, int k, uint32_t n) { double e = 0; for (int i = 0; i < k; i++) if (h[i]) e -= h[i] * log2((double)h[i] / n); return (int)(16 * e / n); }
static int probe(const uint8_t *b, size_t n, int *v) {
    uint32_t m = n < (PROBE_KB << 10) ? n : (PROBE_KB << 10), h0[256] = {0}, hd[3][256] = {{0}}, txt = 0, calls = 0; uint32_t *h1 = calloc(65536, 4);
    for (uint32_t i = 0; i < m; i++) {
        uint8_t c = b[i]; h0[c]++; txt += L_TXT(c);
        if (i >= 1) { hd[0][(uint8_t)(c - b[i-1])]++; h1[b[i-1] << 8 | c]++; }
        if (i >= 2) hd[1][(uint8_t)(c - b[i-2])]++;
        if (i >= 4) hd[2][(uint8_t)(c - b[i-4])]++;
        if (L_CALL(c) && i + 5 <= m) { int32_t x = (int32_t)(b[i+1] | b[i+2] << 8 | b[i+3] << 16 | (uint32_t)b[i+4] << 24); calls += L_IN24(x < 0 ? -x : x); }
    }
    int H0 = ent16(h0, 256, m), D1 = m > 1 ? ent16(hd[0], 256, m - 1) : H0, D2 = m > 2 ? ent16(hd[1], 256, m - 2) : H0, D4 = m > 4 ? ent16(hd[2], 256, m - 4) : H0;
    double e = 0; for (int a = 0; a < 256; a++) { uint32_t s = 0; for (int c = 0; c < 256; c++) s += h1[a << 8 | c];
        for (int c = 0; c < 256; c++) if (h1[a << 8 | c]) e -= h1[a << 8 | c] * log2((double)h1[a << 8 | c] / s); }
    int H1 = m > 1 ? (int)(16 * e / (m - 1)) : H0; free(h1);
    int T = m ? (int)((uint64_t)txt * 255 / m) : 0, C = m ? (int)((uint64_t)calls * 4095 / m) : 0;   /* calls per 4 KB */
    if (v) { v[0] = H0; v[1] = H1; v[2] = D1; v[3] = D2; v[4] = D4; v[5] = T; v[6] = C; }
    return L_H0B(H0) | L_TXB(T) << 2 | L_GAIN(H0 - D2) << 3 | L_GAIN(H0 - D4) << 4 | L_BIG((int32_t)(n >> 20)) << 5 | L_E8B(C) << 6 | L_CTXB(H0 - H1) << 7;
}
int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "wz c IN OUT [route] | wz d IN OUT | wz f IN\n"); return 2; }
    size_t n; uint8_t *b = readf(argv[2], &n);
    if (argv[1][0] == 'f') { int v[7], s = probe(b, n, v); printf("%s s=%d route=%d H0=%d H1=%d D1=%d D2=%d D4=%d T=%d C=%d\n", argv[2], s, L_ROUTE(s), v[0], v[1], v[2], v[3], v[4], v[5], v[6]); return 0; }
    if (argc < 4) return 2;
    if (argv[1][0] == 'c') {
        int r = argc > 4 ? atoi(argv[4]) : L_ROUTE(probe(b, n, 0)), f = r >> 3, be = r & 7;
        uint8_t hd[12] = {'W', 'Z', '1', (uint8_t)r}; for (int i = 0; i < 8; i++) hd[4 + i] = (uint64_t)n >> (8 * i);
        filt(b, n, f, 1);
        if (be == 6) { writef(argv[3], hd, 12, b, n); return 0; }
        if (be < 3 || be == 7) {
            static const int lv[8] = {-3, 1, 3, 0, 0, 0, 0, -7}; size_t cap = ZSTD_compressBound(n); uint8_t *o = malloc(cap);
            size_t z = ZSTD_compress(o, cap, b, n, lv[be]); if (ZSTD_isError(z)) { fprintf(stderr, "zstd error\n"); return 1; }
            writef(argv[3], hd, 12, o, z);
        } else {   /* bsc in blocks of up to 1 GB */
            bsc_init(LIBBSC_FEATURE_FASTMODE);
            static const int bs[3] = {LIBBSC_BLOCKSORTER_ST6, LIBBSC_BLOCKSORTER_ST4, LIBBSC_BLOCKSORTER_BWT};
            FILE *fo = fopen(argv[3], "wb"); fwrite(hd, 1, 12, fo); uint8_t *o = malloc((n < 1024u * MB ? n : 1024u * MB) + LIBBSC_HEADER_SIZE);
            for (size_t p = 0; p < n; ) { int k = (int)(n - p < 1024u * MB ? n - p : 1024u * MB);
                int z = bsc_compress(b + p, o, k, LIBBSC_DEFAULT_LZPHASHSIZE, LIBBSC_DEFAULT_LZPMINLEN, bs[be - 3], LIBBSC_CODER_QLFC_STATIC + (be == 5 ? 0 : 0), LIBBSC_FEATURE_FASTMODE);
                if (z < 0) { fprintf(stderr, "bsc error %d\n", z); return 1; } fwrite(o, 1, z, fo); p += k; }
            fclose(fo);
        }
        return 0;
    }
    if (n < 12 || memcmp(b, "WZ1", 3)) { fprintf(stderr, "not wz\n"); return 1; }
    int r = b[3], f = r >> 3, be = r & 7; uint64_t m = 0; for (int i = 0; i < 8; i++) m |= (uint64_t)b[4 + i] << (8 * i);
    uint8_t *o = malloc(m + 1);
    if (be == 6) { if (n - 12 != m) { fprintf(stderr, "bad store\n"); return 1; } memcpy(o, b + 12, m); }
    else if (be < 3 || be == 7) { size_t z = ZSTD_decompress(o, m, b + 12, n - 12); if (ZSTD_isError(z) || z != m) { fprintf(stderr, "zstd error\n"); return 1; } }
    else if (bsc_init(LIBBSC_FEATURE_FASTMODE) == LIBBSC_NO_ERROR) for (size_t p = 12, q = 0; q < m; ) { int bsz, dsz; if (bsc_block_info(b + p, LIBBSC_HEADER_SIZE, &bsz, &dsz, LIBBSC_FEATURE_FASTMODE)) { fprintf(stderr, "bsc header\n"); return 1; }
        if (bsc_decompress(b + p, bsz, o + q, dsz, LIBBSC_FEATURE_FASTMODE)) { fprintf(stderr, "bsc error\n"); return 1; } p += bsz; q += dsz; }
    filt(o, m, f, 0); writef(argv[3], o, m, 0, 0); return 0;
}
