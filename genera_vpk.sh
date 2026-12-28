#!/bin/bash
# Genera build/vita/alina.vpk a partir de TU copia de Steam de Alina of the Arena 1.2.2.
# Uso (en Git Bash): bash genera_vpk.sh "C:/Program Files (x86)/Steam/steamapps/common/Alina of the Arena"
# La carpeta del juego solo se lee. El VPK que sale lleva codigo traducido de tu juego: es para ti, no lo compartas.
[ -n "$1" ] || { echo 'Uso: bash genera_vpk.sh "carpeta del juego en Steam"'; exit 1; }
J=$(cd "$1" 2>/dev/null && (pwd -W 2>/dev/null || pwd)) || { echo "No existe la carpeta: $1"; exit 1; }
cd "$(dirname "$0")" || exit 1
export VITASDK=/c/vitasdk; export PATH="$VITASDK/bin:/c/msys64/ucrt64/bin:$PATH"
FALTA=0; falta(){ echo "FALTA: $1"; FALTA=1; }
DN="${DOTNET:-$PWD/work/herramientas/dotnet/dotnet.exe}"; [ -x "$DN" ] || DN=$(command -v dotnet)
{ [ -n "$DN" ] && "$DN" --list-sdks 2>/dev/null | grep -q '^1[0-9]\.'; } || falta "SDK de .NET 10 (https://dotnet.microsoft.com/download)"
command -v arm-vita-eabi-g++ >/dev/null || falta "VitaSDK en C:/vitasdk (https://vitasdk.org)"
for l in vitaGL vitashark SceShaccCgExt mathneon vorbisenc vorbis ogg freetype png16 bz2 z taihen_stub; do [ -f "$VITASDK/arm-vita-eabi/lib/lib$l.a" ] || falta "biblioteca de VitaSDK: lib$l (se instala con vdpm)"; done
command -v ninja >/dev/null || falta "ninja (en MSYS2: pacman -S mingw-w64-ucrt-x86_64-ninja)"
python -I -c "import PIL" 2>/dev/null || falta "Python 3 con Pillow (https://python.org y despues: pip install pillow)"
[ $FALTA = 0 ] || { echo; echo "Instala lo que falta y vuelve a ejecutar."; exit 1; }
H=$(sha256sum "$J/Alina of the Arena_Data/Managed/Assembly-CSharp.dll" 2>/dev/null | cut -c1-64)
[ -n "$H" ] || { echo "En esa carpeta no esta el juego: $J"; exit 1; }
[ "$H" = 52c2aada4d06de6ede0a667b53a3086792c02c56cd4eb4026d222b7177654296 ] || [ -n "$FORZAR" ] || { echo "Tu copia no es la 1.2.2 (build 20395701), la unica probada. Para intentarlo igualmente: FORZAR=1 bash genera_vpk.sh ..."; exit 1; }
export ALINA_JUEGO="$J" ALINA_DATA="$J/Alina of the Arena_Data" DOTNET="$DN" SOLO=1 HILOS=${HILOS:-3}
mkdir -p work build generado
echo "1/4 Leyendo las escenas..."; python tools/datos/clases.py work/clases.txt > build/clases.log 2>&1 || { tail -5 build/clases.log; exit 1; }
echo "2/4 Traduciendo el codigo del juego..."; bash tools/traducir.sh -c > build/traducir.log 2>&1 || { tail -15 build/traducir.log; exit 1; }
bash tools/nombres_prueba.sh > /dev/null
echo "3/4 y 4/4 Compilando y empaquetando (un buen rato)..."; bash tools/vita.sh > build/vita.log 2>&1 || { grep -E 'error|undefined' build/vita.log | head -15; echo "Fallo: mira build/vita.log"; exit 1; }
[ -f build/vita/alina.vpk ] || { echo "Fallo: mira build/vita.log"; exit 1; }
echo; echo "Listo: $PWD/build/vita/alina.vpk"
echo "Lleva codigo traducido de tu juego (no lo compartas). No lleva datos: los prepara la consola desde tus archivos."
