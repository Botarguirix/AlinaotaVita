#!/bin/bash
# Compila la version de PC (solo lo que cambio). Uso: tools/pc.sh [O0|O1]
cd "$(dirname "$0")/.."; export PATH=/c/msys64/ucrt64/bin:$PATH; OPT=${1:-O1}; B=build/pc_$OPT; mkdir -p $B
cat > $B/build.ninja <<N
builddir = $B
cxx = g++ -std=gnu++20 -$OPT -g1 -fwrapv -fno-strict-aliasing -fno-exceptions -fno-rtti -fno-asynchronous-unwind-tables -w -Imotor -Igenerado
rule cc
  command = \$cxx -MMD -MF \$out.d -c \$in -o \$out
  depfile = \$out.d
  deps = gcc
rule pch
  command = \$cxx -x c++-header -MMD -MF \$out.d -c \$in -o \$out
  depfile = \$out.d
  deps = gcc
rule ld
  command = g++ -o \$out @\$out.rsp \$libs
  rspfile = \$out.rsp
  rspfile_content = \$in
build $B/inc/decl.h.gch: pch generado/decl.h
N
O=""; for f in generado/*.cpp; do o=$B/g_$(basename $f .cpp).o; O="$O $o"; printf 'build %s: cc %s | %s/inc/decl.h.gch\n  cxx = g++ -I%s/inc -std=gnu++20 -%s -g1 -fwrapv -fno-strict-aliasing -fno-exceptions -fno-rtti -fno-asynchronous-unwind-tables -w -Imotor -Igenerado\n' $o $f $B $B $OPT >> $B/build.ninja; done
for f in $(find motor pruebas plataforma -name '*.cpp' ! -name vita.cpp ! -name 'conv_*.cpp'); do o=$B/m_$(basename $f .cpp).o; O="$O $o"; printf 'build %s: cc %s\n' $o $f >> $B/build.ninja; done
printf 'build %s/alina.exe: ld %s\n  libs = -static -Wl,--stack,16777216 -lSDL2 -lopengl32 -lole32 -loleaut32 -limm32 -lwinmm -lversion -lsetupapi -lcfgmgr32 -lgdi32 -luser32 -lshell32 -luuid -liconv -lpthread\ndefault %s/alina.exe\n' $B "$O" $B >> $B/build.ninja
ninja -j${HILOS:-8} -f $B/build.ninja ${@:2}
