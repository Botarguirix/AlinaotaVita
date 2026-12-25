#!/bin/bash
cd "$(dirname "$0")/.."; f=generado/nombres_prueba.h; K=$(grep -oE 'T_System_Collections_Generic_List_1_System_String__\w+' generado/tipos.h | head -1)
n(){ grep -h -A1 -F "// System.Collections.Generic.List\`1<System.String>::$1" generado/cod*.cpp | grep -oE '\bm_List_1_\w+' | head -1; }
{ echo "#define PR_KList (&K_$K)"; echo "#define PR_ListCtor $(n '.ctor()')"; echo "#define PR_ListAdd $(n 'Add(')"; echo "#define PR_ListClear $(n 'Clear(')"; echo "#define PR_ListGet $(n 'get_Item(')"; } > $f; cat $f
