#!/bin/bash
# Traduce, compila en PC y, si se pide, juega un guion. Uso: tools/todo.sh [guion]
cd "$(dirname "$0")/.."; bash tools/traducir.sh -c > build/tr.log 2>&1 || { tail -20 build/tr.log; exit 1; }; bash tools/nombres_prueba.sh > /dev/null; bash tools/pc.sh ${O:-O0} > build/pc.log 2>&1 || { grep -E 'error|undefined' build/pc.log | sort -u | cut -c1-250 | head -20; echo FALLO; exit 1; }
[ -n "$1" ] && bash tools/juega.sh $1 ${O:-O0}
