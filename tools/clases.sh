#!/bin/bash
# Partida automatica con cada clase de personaje (guardado de prueba con las 8 abiertas y la N marcada). Uso: tools/clases.sh "0 1 2" [cuadros]; con PASO=1 fotos del menu.
cd "$(dirname "$0")/.."; export PATH=/c/msys64/ucrt64/bin:$PATH LIGERO=${LIGERO-1}; N=${2:-9000}; mkdir -p work/robot
for c in $1; do ( g=work/robot/gc$c; rm -rf $g; mkdir -p $g/Save; rm -f work/robot/c${c}_*
  { printf '{"itemPackLimit":1,"trinketLimit":2,"lastDifficultyType":0,"lastDifficultyValue":0,"defeatIndexOfStage":-1,"difficultCeilLimitRate":1,"unlockedCards":[],"unlockedItems":[],"unlockedTrinkets":[],"seenEnemys":[],"defeatEnemys":[],"unlockedFunc":[],"lastSelecedClassIndex":%s,"unlockedClasses":[' $c; k=
    for n in General Bandit Hunter Mercenary Nothing Pyromancer Samurai Warrior; do printf '%s{"key":"StartClass%s","isNew":true,"hasWin":false,"bestDifficulty":0,"isHardcoreMode":false}' "$k" $n; k=,; done; printf '],"lastIsHardcoreMode":false}'; } > $g/Save/unlocked.sav
  { printf "240 boton X\n420 foto work/robot/c${c}_1.bmp\n430 boton X\n600 foto work/robot/c${c}_2.bmp\n610 boton X\n1100 boton X\n1160 robot $((300+c)) ${FACIL:-1}\n"; for ((i=3;i<=9;i++)); do echo "$((1160+(N-1160)*(i-2)/7-5)) foto work/robot/c${c}_$i.bmp"; done; echo "$N fin x"; } > work/robot/c$c.txt
  AVISOS=2 timeout ${TOPE:-75} build/pc_${O:-O1}/alina.exe -guion work/robot/c$c.txt -calla -idioma 34 -guardado $g > work/robot/c$c.log 2>&1; echo "clase $c rc $? $(grep -o '"startClassKey": "[A-Za-z]*"' $g/Save/gameProgress.sav 2>/dev/null)"
  for f in work/robot/c${c}_*.bmp; do [ -f $f ] && ffmpeg -y -v error -i $f -vf scale=480:-1 ${f%.bmp}.png && rm $f; done
  ffmpeg -y -v error -i work/robot/c${c}_%d.png -vf tile=3x3 -frames:v 1 -update 1 work/robot/hc$c.png ) & done; wait
cat $(for c in $1; do echo work/robot/c$c.log; done) | grep -aE '^\[(excepcion|falta|fallo|error|motor\] (falta|clase))|\[aviso\]' | grep -av 'SteamS\|DOTWEEN' | cut -c1-220 | sort | uniq -c | sort -rn | head -40
