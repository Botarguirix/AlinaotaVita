// Conversor en el PC, para comparar con los programas de tools/datos. Uso: conv DATOS DESTINO [img|son|todo]
#include "conv.h"
#include <stdlib.h>
#include <filesystem>
#include <time.h>
int main(int n, char** v)
{
    if (n < 3) { puts("uso: conv DATOS DESTINO [img|son]"); return 2; }
    std::string d = v[1], o = v[2], q = n > 3 ? v[3] : "todo", e; std::filesystem::create_directories(o + "/img"); std::filesystem::create_directories(o + "/son"); std::filesystem::create_directories(o + "/fuentes");
    auto paso = [&](const char* nom, bool (*f)(const std::string&, const std::string&, conv::Avance, void*, std::string&)) { time_t t = time(0); if (!f(d, o, nullptr, nullptr, e)) { printf("%s: FALLO %s\n", nom, e.c_str()); exit(1); } printf("%s: bien, %ld s\n", nom, (long)(time(0) - t)); };
    if (q == "img" || q == "todo") paso("imagenes", conv::imagenes);
    if (q == "son" || q == "todo") paso("sonidos", conv::sonidos);
    if (q == "completo") { if (!conv::todo(d + "/..", o, "../_VitaComun/recursos/fuentes", nullptr, nullptr, e)) { printf("FALLO %s\n", e.c_str()); return 1; } puts("completo: bien"); return 0; }
    if (q == "letras" || q == "pak" || q == "todo") {
        conv::Bytes t; std::string loc = d + "/../Localization";
        if (!conv::letras(d, loc, o, nullptr, nullptr, t, e, "../_VitaComun/recursos/fuentes")) { printf("letras: %s; uso work/letras.bin\n", e.c_str()); conv::lee_archivo("work/letras.bin", t); }
        else { conv::escribe(o + "/letras.bin", "", 0, t.data(), t.size()); printf("letras: bien\n"); }
        if (q != "letras") { time_t a = time(0); if (!conv::escenas(d, o, t, nullptr, nullptr, e)) { printf("escenas: FALLO %s\n", e.c_str()); return 1; } printf("escenas: bien, %ld s\n", (long)(time(0) - a)); }
    }
    return 0;
}
