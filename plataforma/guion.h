#pragma once
// Guiones de prueba: pulsaciones en cuadros fijos. Formato: cuadro orden arg x y
#include "unity.h"
#include <stdio.h>
#include <stdlib.h>
struct Paso { int c; std::string q, a; float x, y; }; static std::vector<Paso> pasos; static bool guion; static int cuadro; static uint32_t gBot; static V2 gRat{ -100, -100 }; static uint8_t gRb; static V2 gLs, gRs; static std::vector<std::pair<int, uint32_t>> sueltaB; static int sueltaR = -1;
extern bool robot_on; void robot_semilla(int); uint32_t robot(int); extern int robot_facil;
static int boton(const std::string& s) { static const std::pair<const char*, int> T[] = { { "X", B_SUR }, { "O", B_ESTE }, { "C", B_OESTE }, { "T", B_NORTE }, { "ARR", B_ARR }, { "ABA", B_ABA }, { "IZQ", B_IZQ }, { "DER", B_DER }, { "L", B_L }, { "R", B_R }, { "LT", B_LT }, { "RT", B_RT }, { "START", B_START }, { "SELECT", B_SELECT } }; for (auto& t : T) if (s == t.first) return t.second; registro("boton desconocido %s\n", s.c_str()); return 0; }
static void guion_lee(const std::string& t) { size_t i = 0; while (i < t.size()) { size_t j = t.find('\n', i); if (j == std::string::npos) j = t.size(); std::string l = t.substr(i, j - i); i = j + 1; char q[40] = "", x[200] = ""; Paso p{}; if (sscanf(l.c_str(), "%d %39s %199s %f %f", &p.c, q, x, &p.x, &p.y) < 2) continue; p.q = q; p.a = x; pasos.push_back(p); } guion = !pasos.empty(); }
extern int dib_viejo;
static void guion_entrada(EstEnt& e)
{
    for (size_t i = 0; i < sueltaB.size(); i++) if (cuadro >= sueltaB[i].first) { gBot &= ~sueltaB[i].second; sueltaB.erase(sueltaB.begin() + i--); } if (sueltaR >= 0 && cuadro >= sueltaR) { gRb = 0; sueltaR = -1; }
    for (auto& p : pasos) if (p.c == cuadro) { if (p.q == "boton") { int b = boton(p.a); gBot |= b; sueltaB.push_back({ cuadro + (p.x > 0 ? (int)p.x : 4), b }); } else if (p.q == "modo") dib_viejo = atoi(p.a.c_str()); else if (p.q == "raton") gRat = { p.x, pantH - p.y }; else if (p.q == "clic") { gRb = p.a == "der" ? 2 : 1; if (p.x || p.y) gRat = { p.x, pantH - p.y }; sueltaR = cuadro + 4; } else if (p.q == "baja") gRb = 1; else if (p.q == "sube") gRb = 0; else if (p.q == "robot") { robot_semilla(atoi(p.a.c_str())); robot_facil = p.x > 0 ? (int)p.x : 1; } else if (p.q == "ls") gLs = { p.x, p.y }; else if (p.q == "rs") gRs = { p.x, p.y }; }
    e.bot = robot_on ? robot(cuadro) : gBot; e.raton = gRat; e.rb = gRb; e.ls = gLs; e.rs = gRs;
}
