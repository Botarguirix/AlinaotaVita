#!/bin/bash
# Traduce el codigo del juego (copia local) a C++ en generado/
cd "$(dirname "$0")/.."; R=$(pwd -W 2>/dev/null || pwd)
DN="${DOTNET:-$R/work/herramientas/dotnet/dotnet.exe}"; [ -x "$DN" ] || DN=$(command -v dotnet); J="${ALINA_JUEGO:-work/juego/original}"
export DOTNET_CLI_TELEMETRY_OPTOUT=1 DOTNET_NOLOGO=1 DOTNET_CLI_HOME="$R/work/herramientas/dotnet_home" NUGET_PACKAGES="$R/work/herramientas/nuget"
if [ "$1" = "-c" ]; then "$DN" build tools/traductor -c Release -v q 2>&1 | grep -E 'error' | sort -u; [ ${PIPESTATUS[0]} = 0 ] || exit 1; fi
"$DN" work/bin_traductor/traductor.dll "$J/Alina of the Arena_Data/Managed" work/clases.txt tools/traductor/sustituciones.txt motor generado
