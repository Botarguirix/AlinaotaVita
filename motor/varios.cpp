// Piezas pequeñas que el juego apenas usa: letras del sistema y teclado en pantalla.
#include "decl.h"
#include "unity.h"
NAT(uint8_t, N_UnityEngine_Font__HasCharacter_1_Int32, Obj*, int32_t) { return 0; } NAT(uint8_t, N_UnityEngine_Font__get_dynamic_0, Obj*) { return 1; } NAT(int32_t, N_UnityEngine_Font__get_fontSize_0, Obj*) { return 16; } NAT(Obj*, N_UnityEngine_Font__get_material_0, Obj*) { return man(mat_ui()); }
NAT(uint32_t, N_UnityEngine_TextCore_LowLevel_FontEngine__GetGlyphIndex_1, uint32_t c) { static int n; if (n++ < 40) registro("[letras] caracter sin dibujo: U+%04X\n", c); return 0; }
NAT(int32_t, N_UnityEngine_TextCore_LowLevel_FontEngine__LoadFontFace_With_Size_FromFont_Internal_2, Obj*, int32_t) { return 1; } NAT(uint8_t, N_UnityEngine_TextCore_LowLevel_FontEngine__TryGetGlyphWithUnicodeValue_Internal_3, uint32_t c, int32_t, intptr_t) { static int n; if (n++ < 40) registro("[letras] caracter sin dibujo: U+%04X\n", c); return 0; }
// Primera partida: usar el idioma de la consola si el juego lo trae (numeros de idioma de Unity)
extern int idioma_sistema; NAT(Obj*, N_Survivor_MainController__GetLocalizationKeyAtFirstPlay_0, Obj*) { switch (idioma_sistema) { case 6: case 41: return il_cad("zht"); case 40: return il_cad("zhs"); case 34: return il_cad("esp"); case 15: return il_cad("ger"); case 22: return il_cad("jpn"); case 23: return il_cad("kor"); case 30: return il_cad("rus"); default: return il_cad("eng"); } }
