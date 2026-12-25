#!/bin/bash
# Ejecuta un guion de prueba en PC y convierte las fotos. Uso: tools/juega.sh guion [O0|O1]
cd "$(dirname "$0")/.."; export PATH=/c/msys64/ucrt64/bin:$PATH; O=${2:-O0}; mkdir -p work/fotos; rm -f work/fotos/*.bmp $(grep -o "work/fotos/[a-z0-9_]*" $1 | sed "s/$/.png/"); T0=$(date +%s)
timeout ${TOPE:-100} build/pc_$O/alina.exe -guion $1 -calla ${EXTRA} > build/ju.txt 2>&1; r=$?; grep -v '^COLGADO' build/ju.txt | cut -c1-${ANCHO:-260} | awk '{n[$0]++; if(n[$0]<3) print}' | head -${LIN:-60}; echo "rc $r $(($(date +%s)-T0)) s"
grep '^COLGADO' build/ju.txt | head -4 | cut -d: -f2 | xargs -r addr2line -f -s -e build/pc_$O/alina.exe | paste - - | head -${PILA:-30}
for f in work/fotos/*.bmp; do [ -f $f ] && ffmpeg -y -v error -i $f ${f%.bmp}.png && rm $f; done; true
