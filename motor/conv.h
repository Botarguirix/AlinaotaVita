// Conversor de datos: de los archivos originales del juego (copia del jugador) al formato del motor. El mismo codigo en el PC y
// en la Vita. Las referencias son los programas de tools/datos/*.py.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>
namespace conv {
typedef std::vector<uint8_t> Bytes;
struct Lector { // lee numeros en el orden del archivo; si se sale, ok queda en false y devuelve ceros
    const uint8_t* b; size_t n, p = 0; bool ok = true, grande = false;
    Lector(const uint8_t* b, size_t n, size_t p = 0) : b(b), n(n), p(p) {}
    void crudo(void* d, size_t k) { if (p + k > n || p + k < p) { ok = false; memset(d, 0, k); return; } memcpy(d, b + p, k); p += k; }
    template<class T> T num() { T v; crudo(&v, sizeof v); if (grande) { uint8_t* q = (uint8_t*)&v; for (size_t i = 0; i < sizeof v / 2; i++) { uint8_t t = q[i]; q[i] = q[sizeof v - 1 - i]; q[sizeof v - 1 - i] = t; } } return v; }
    uint8_t u8() { return num<uint8_t>(); } int32_t i32() { return num<int32_t>(); } uint32_t u32() { return num<uint32_t>(); } int64_t i64() { return num<int64_t>(); }
    void salta(size_t k) { if (p + k > n) ok = false; else p += k; }
    void alinea() { p = (p + 3) & ~(size_t)3; }
    std::string cad() { uint32_t k = u32(); if (p + k > n) { ok = false; return ""; } std::string s((const char*)b + p, k); p += k; alinea(); return s; }
};
struct Objeto { int64_t pid; size_t p; uint32_t tam; int clase; };
struct Archivo { std::string nombre; Bytes b; std::vector<Objeto> o; std::vector<std::string> externos; };
extern const char* const ARCHIVOS[8]; // los de tools/datos/sf.py, en ese orden
bool abre(const std::string& datos, const char* nombre, Archivo& a); // datos = carpeta "Alina of the Arena_Data"
bool lee_archivo(const std::string& ruta, Bytes& b);
bool lee_trozo(const std::string& ruta, uint64_t desde, size_t tam, Bytes& b);
bool escribe(const std::string& ruta, const void* cab, size_t ncab, const void* d, size_t nd); // a un temporal y se renombra
typedef bool (*Avance)(void* ctx, const char* que, int hecho, int total); // false = parar
bool imagenes(const std::string& datos, const std::string& destino, Avance, void* ctx, std::string& error);
bool sonidos(const std::string& datos, const std::string& destino, Avance, void* ctx, std::string& error);
// letras: añade al atlas de la fuente las que Unity crea sobre la marcha y devuelve sus tablas (como work/letras.bin)
bool letras(const std::string& datos, const std::string& localizacion, const std::string& destino, Avance, void* ctx, Bytes& tablas, std::string& error, const std::string& carpeta_ttf = "");
bool escenas(const std::string& datos, const std::string& destino, const Bytes& letras, Avance, void* ctx, std::string& error); // juego.pak
// comprueba la copia y convierte todo. origen = carpeta con "Alina of the Arena_Data" y "Localization"
bool hay_originales(const std::string& origen);
bool todo(const std::string& origen, const std::string& destino, const std::string& carpeta_ttf, Avance, void* ctx, std::string& error);
}
