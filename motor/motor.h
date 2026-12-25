#pragma once
#include "il.h"
#include <string>
std::string u8(Obj* s); std::u16string u16(const std::string&); Obj* gc_cadena(int n); Klass* il_klass(Obj* tipo); int64_t il_entero(Klass*, const void*); void il_guarda(Klass*, void*, int64_t); Obj* il_boxi(Klass*, int64_t); std::string il_enumtxt(Klass*, int64_t);
static inline int slen(Obj* s) { return *(int32_t*)(s + 1); } static inline uint16_t* sdat(Obj* s) { return (uint16_t*)((char*)(s + 1) + 4); }
static inline Obj* il_cad(const std::string& s) { return il_cad(s.c_str()); }
std::string num_f(double v, bool simple, const std::string& f); std::string num_i(int64_t v, uint64_t u, bool sig, int bytes, const std::string& f); extern std::string ruta_guardado, ruta_datos;
void registro(const char* f, ...);
