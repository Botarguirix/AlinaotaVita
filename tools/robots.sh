#!/bin/bash
# Varias partidas automaticas a la vez en PC. Uso: tools/robots.sh "1 2 3" [cuadros] ; fotos en work/fotos/rN_*.png
cd "$(dirname "$0")/.."; export PATH=/c/msys64/ucrt64/bin:$PATH; N=${2:-18000}; O=${O:-O1}; export LIGERO=${LIGERO-1}; mkdir -p work/robot; T0=$(date +%s)
for s in $1; do ( g=work/robot/g$s; [ -z "$SIGUE" ] && rm -rf $g; mkdir -p $g; rm -f work/robot/r${s}_*; { [ -z "$MENU" ] && printf "120 boton X\n240 boton ABA\n260 boton X\n700 boton X\n"; echo "$([ -z "$MENU" ] && echo 760 || echo 100) robot $s ${FACIL:-1}"; for ((i=1;i<=9;i++)); do echo "$((N*i/9-5)) foto work/robot/r${s}_$i.bmp"; done; echo "$N fin x"; } > work/robot/r$s.txt
  TRAZA=1 AVISOS=2 timeout ${TOPE:-75} build/pc_$O/alina.exe -guion work/robot/r$s.txt -calla -idioma ${IDIOMA:-34} -guardado $g > work/robot/r$s.log 2>&1; echo "semilla $s rc $? cuadros $(grep -ac '^\[ritmo\]' work/robot/r$s.log)00x3"
  for f in work/robot/r${s}_*.bmp; do [ -f $f ] && ffmpeg -y -v error -i $f -vf scale=480:-1 ${f%.bmp}.png && rm $f; done
  ls work/robot/r${s}_9.png >/dev/null 2>&1 && ffmpeg -y -v error -i work/robot/r${s}_%d.png -vf tile=3x3 -frames:v 1 -update 1 work/robot/h$s.png ) & done; wait
echo "$(($(date +%s)-T0)) s"; cat $(for s in $1; do echo work/robot/r$s.log; done) | grep -aE '^\[(excepcion|falta|fallo|error|motor\] (falta|clase))|\[aviso\]' | grep -av 'SteamS\|DOTWEEN' | cut -c1-220 | sort | uniq -c | sort -rn | head -${LIN:-40}
