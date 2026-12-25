#!/bin/bash
# Compila lo cambiado del motor y juega un guion con partida limpia. Uso: tools/pj.sh guion [f1 f2 f3 f4]
cd "$(dirname "$0")/.."; bash tools/pc.sh O0 2>&1 | grep -E 'error|undefined' && exit 1
G=work/guardado_t; [ -z "$SIGUE" ] && rm -rf $G; mkdir -p $G; TRAZA=${TRAZA-1} AVISOS=2 EXTRA="-guardado $G" LIN=${LIN:-80} bash tools/juega.sh $1 | sed '1,/escena GamePlay/d'; [ -n "$2" ] && bash tools/hoja.sh ${@:2}; true
