#!/bin/bash
# Junta cuatro fotos de work/fotos en work/fotos/j.png. Uso: tools/hoja.sh c1 c2 c3 c4
cd "$(dirname "$0")/../work/fotos"
ffmpeg -y -v error -i $1.png -i $2.png -i $3.png -i $4.png -filter_complex "[0][1]hstack[a];[2][3]hstack[b];[a][b]vstack,scale=1440:-1" j.png
