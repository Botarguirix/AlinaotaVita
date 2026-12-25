#!/bin/bash
# Traduce a nombres las pilas de fallo de un registro. Uso: tools/pilas.sh registro [lineas]
cd "$(dirname "$0")/.."; export PATH=/c/msys64/ucrt64/bin:$PATH
grep -a '^COLGADO' $1 | sort -u | while read -r l; do echo "$l" | cut -d: -f2 | xargs addr2line -f -s -e build/pc_${O:-O0}/alina.exe | paste - - | grep -v 'std\|_ZN\|__gnu\|il_error\|il_nre' | cut -c1-90 | head -${2:-7}; echo; done
