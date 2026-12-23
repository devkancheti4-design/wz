#!/bin/sh
# Static libzstd is preferred: dynamic loading adds start-up time, which the Weissman formula punishes.
# Builds wz (Weissman route codec) and wza (AITDCC-formula build). Needs a C/C++ compiler, cmake, and zstd (lib + header).
set -e
[ -d libbsc ] || git clone --depth 1 https://github.com/IlyaGrebnov/libbsc.git
[ -f libbsc/build/libbsc.a ] || (mkdir -p libbsc/build && cd libbsc/build && cmake .. -DCMAKE_BUILD_TYPE=Release >/dev/null && make bsc >/dev/null)
ZI=${ZSTD_INC:-$(pkg-config --cflags libzstd 2>/dev/null || true)}; ZL=${ZSTD_LIB:-$(pkg-config --libs libzstd 2>/dev/null || true)}
if [ -z "$ZL" ]; then if [ -d /opt/homebrew/include ]; then ZI="-I/opt/homebrew/include"; ZL="-L/opt/homebrew/lib -lzstd"; [ -f /opt/homebrew/lib/libzstd.a ] && ZL=/opt/homebrew/lib/libzstd.a; else ZL="-lzstd"; fi; fi
cc -O2 -fwrapv -Ilibbsc $ZI -c src/wz.c -o wz.o && c++ wz.o libbsc/build/libbsc.a $ZL -o wz
cc -O2 -fwrapv -DAIT -DPROBE_KB=64 -Ilibbsc $ZI -c src/wz.c -o wza.o && c++ wza.o libbsc/build/libbsc.a $ZL -o wza
cc -O2 -fwrapv proofs/prove.c -o prove && ./prove | tail -1
cc -O2 -fwrapv proofs/prove_ait.c -o prove_ait && ./prove_ait
