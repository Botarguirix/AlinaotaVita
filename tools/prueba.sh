#!/bin/bash
# Compila lo cambiado, pasa las pruebas y, si se cuelga, traduce las direcciones a nombres
cd "$(dirname "$0")/.."; export PATH=/c/msys64/ucrt64/bin:$PATH; O=${1:-O0}; bash tools/pc.sh $O > build/pc_$O.log 2>&1 || { grep -E 'error|undefined' build/pc_$O.log | cut -c1-240 | sort -u | head -20; exit 1; }
build/pc_$O/alina.exe prueba work/ref > build/pr_$O.txt 2>&1; r=$?; grep -v '^COLGADO' build/pr_$O.txt | cut -c1-300 | head -${LIN:-50}; echo "rc $r"; grep '^COLGADO' build/pr_$O.txt | cut -d: -f2 | xargs -r addr2line -f -s -e build/pc_$O/alina.exe | paste - - | head -24
