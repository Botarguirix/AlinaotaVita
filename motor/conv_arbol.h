// Lectura generica de un objeto de Unity siguiendo su forma (conv_arboles.h): lo mismo que read_typetree de UnityPy
#pragma once
#include "conv.h"
#include <deque>
namespace conv {
struct Val {
    enum Tipo : uint8_t { NADA, ENTERO, REAL, TEXTO, BYTES, LISTA, CAMPOS } t = NADA; int64_t i = 0; double d = 0; std::string s;
    std::vector<Val> v; std::vector<uint16_t> k; // LISTA: v; CAMPOS: v con sus nombres en k
    const Val& operator[](const char* nombre) const; const Val& operator[](size_t n) const; bool tiene(const char*) const;
    size_t n() const { return t == BYTES ? s.size() : v.size(); }
    double f() const { return t == REAL ? d : (double)i; } int64_t e() const { return t == REAL ? (int64_t)d : i; }
};
bool lee_arbol(const uint8_t* b, size_t n, int clase, Val& v); // n = fin del objeto, b+0 = su principio
}
