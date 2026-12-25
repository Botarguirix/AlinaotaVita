#!/bin/bash
# Traduce el codigo del juego (copia local) a C++ en generado/
cd "$(dirname "$0")/.."; R=$(pwd -W 2>/dev/null || pwd)
export DOTNET_ROOT="$R/work/herramientas/dotnet" DOTNET_CLI_TELEMETRY_OPTOUT=1 DOTNET_NOLOGO=1 DOTNET_CLI_HOME="$R/work/herramientas/dotnet_home" NUGET_PACKAGES="$R/work/herramientas/nuget"
if [ "$1" = "-c" ]; then "$DOTNET_ROOT/dotnet.exe" build tools/traductor -c Release -v q 2>&1 | grep -E 'error' | sort -u; fi
"$DOTNET_ROOT/dotnet.exe" work/bin_traductor/traductor.dll "work/juego/original/Alina of the Arena_Data/Managed" work/clases.txt tools/traductor/sustituciones.txt motor generado
