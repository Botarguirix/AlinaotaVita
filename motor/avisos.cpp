// Mensajes del juego (Debug.Log).
#include "decl.h"
#include "motor.h"
#include <stdio.h>
#include <stdlib.h>
int avisos_nivel = getenv("AVISOS") ? atoi(getenv("AVISOS")) : 1; // 0 nada, 1 errores, 2 tambien avisos, 3 todo
static void di(int n, const char* t, Obj* m) { if (n > avisos_nivel) return; std::string s = !m ? "null" : m->k == KString ? u8(m) : (m->k->fl & KF_VT) ? m->k->full : ((m->k->base) && il_es(m->k, KArg->base->base)) ? std::string(m->k->full) + ": " + u8(((T_System_Exception*)m)->f2__message) : m->k->full; registro("[%s] %s\n", t, s.c_str()); }
NAT(void, N_UnityEngine_Debug___cctor_0) {}
NAT(void, N_UnityEngine_Debug__LogError_1, Obj* m) { di(1, "error", m); }
NAT(void, N_UnityEngine_Debug__LogError_2, Obj* m, Obj*) { di(1, "error", m); }
NAT(void, N_UnityEngine_Debug__LogErrorFormat_2, Obj* m, Obj*) { di(1, "error", m); }
NAT(void, N_UnityEngine_Debug__LogErrorFormat_3, Obj*, Obj* m, Obj*) { di(1, "error", m); }
NAT(void, N_UnityEngine_Debug__LogException_1, Obj* m) { di(1, "excepcion", m); }
NAT(void, N_UnityEngine_Debug__LogException_2, Obj* m, Obj*) { di(1, "excepcion", m); }
NAT(void, N_UnityEngine_Debug__LogWarning_1, Obj* m) { di(2, "aviso", m); }
NAT(void, N_UnityEngine_Debug__LogWarning_2, Obj* m, Obj*) { di(2, "aviso", m); }
NAT(void, N_UnityEngine_Debug__LogWarningFormat_2, Obj* m, Obj*) { di(2, "aviso", m); }
NAT(void, N_UnityEngine_Debug__LogWarningFormat_3, Obj*, Obj* m, Obj*) { di(2, "aviso", m); }
NAT(void, N_UnityEngine_Debug__Log_1, Obj* m) { di(3, "log", m); }
NAT(void, N_UnityEngine_Debug__Log_2, Obj* m, Obj*) { di(3, "log", m); }
NAT(void, N_UnityEngine_Debug__LogFormat_2, Obj* m, Obj*) { di(3, "log", m); }
