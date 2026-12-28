// Sonidos: FSB5 (Vorbis) -> .snd ('ASND', frecuencia, canales, muestras, bloque, tamano, IMA-ADPCM en bloques de WAV).
// La cabecera Vorbis que FMOD quita se rehace con libvorbisenc; el ADPCM imita al de ffmpeg (adpcm_ima_wav).
#include "conv.h"
#include "conv_tablas.h"
#include <map>
#include <math.h>
#include <algorithm>
#include <vorbis/vorbisenc.h>
namespace conv {
struct Ajuste { Bytes libro; int corto, largo; };
static bool ajuste(uint32_t crc, Ajuste& a)
{
    for (auto& v : VORBIS_AJUSTES) if (v.crc == crc)
    {
        vorbis_info vi; vorbis_comment vc; vorbis_dsp_state vd; vorbis_info_init(&vi); vorbis_comment_init(&vc); ogg_packet p1, p2, p3;
        float q = -.1f + 1.1f * (v.q - 1) / 99; int uno = 1;
        bool ok = !vorbis_encode_setup_vbr(&vi, v.ch, v.hz, q) && !vorbis_encode_ctl(&vi, OV_ECTL_COUPLING_SET, &uno) && !vorbis_encode_setup_init(&vi);
        if (ok && !vorbis_analysis_init(&vd, &vi)) { vorbis_analysis_headerout(&vd, &vc, &p1, &p2, &p3); a.libro.assign(p3.packet, p3.packet + p3.bytes); a.corto = vorbis_info_blocksize(&vi, 0); a.largo = vorbis_info_blocksize(&vi, 1); vorbis_dsp_clear(&vd); } else ok = false;
        vorbis_comment_clear(&vc); vorbis_info_clear(&vi); return ok;
    }
    return false;
}
static int log2i(int v) { int n = 0; while (v > 1) v >>= 1, n++; return n; }
// Decodifica los paquetes (tamano de 2 bytes delante) a PCM de 16 bits intercalado
static bool decodifica(const uint8_t* d, size_t n, int ch, int hz, const Ajuste& a, size_t muestras, std::vector<int16_t>& pcm)
{
    uint8_t id[30] = { 1, 'v','o','r','b','i','s', 0,0,0,0, (uint8_t)ch }; uint32_t f = hz; memcpy(id + 12, &f, 4); id[28] = log2i(a.corto) | log2i(a.largo) << 4; id[29] = 1;
    uint8_t com[16] = { 3, 'v','o','r','b','i','s', 0,0,0,0, 0,0,0,0, 1 };
    vorbis_info vi; vorbis_comment vc; vorbis_info_init(&vi); vorbis_comment_init(&vc);
    auto paq = [](const uint8_t* b, long n, int bos, int64_t num) { ogg_packet p; p.packet = (unsigned char*)b; p.bytes = n; p.b_o_s = bos; p.e_o_s = 0; p.granulepos = -1; p.packetno = num; return p; };
    ogg_packet p1 = paq(id, 30, 1, 0), p2 = paq(com, 16, 0, 1), p3 = paq(a.libro.data(), a.libro.size(), 0, 2);
    bool ok = !vorbis_synthesis_headerin(&vi, &vc, &p1) && !vorbis_synthesis_headerin(&vi, &vc, &p2) && !vorbis_synthesis_headerin(&vi, &vc, &p3);
    vorbis_dsp_state vd; vorbis_block vb;
    if (ok && (ok = !vorbis_synthesis_init(&vd, &vi)))
    {
        vorbis_block_init(&vd, &vb); pcm.clear(); pcm.reserve(muestras * ch); int64_t num = 3;
        for (size_t p = 0; p + 2 <= n && pcm.size() < muestras * ch;)
        {
            uint16_t k; memcpy(&k, d + p, 2); p += 2; if (!k || p + k > n) break;
            ogg_packet q = paq(d + p, k, 0, num++); p += k;
            if (!vorbis_synthesis(&vb, &q)) vorbis_synthesis_blockin(&vd, &vb);
            float** s; int m; while ((m = vorbis_synthesis_pcmout(&vd, &s)) > 0) { for (int i = 0; i < m && pcm.size() < muestras * ch; i++) for (int c = 0; c < ch; c++) { long v = lrintf(s[c][i] * 32768.f); pcm.push_back(v < -32768 ? -32768 : v > 32767 ? 32767 : v); } vorbis_synthesis_read(&vd, m); }
        }
        pcm.resize(muestras * ch); vorbis_block_clear(&vb); vorbis_dsp_clear(&vd);
    }
    vorbis_comment_clear(&vc); vorbis_info_clear(&vi); return ok;
}
static void adpcm(const std::vector<int16_t>& pcm, int ch, size_t nf, Bytes& o)
{
    static const int PASOS[89] = { 7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767 };
    static const int INDICES[16] = { -1,-1,-1,-1,2,4,6,8, -1,-1,-1,-1,2,4,6,8 };
    const size_t bloque = 1024, porB = (bloque - 4 * ch) * 8 / (4 * ch) + 1; int pred[2] = {}, ind[2] = {};
    auto m = [&](size_t i, int c) { return i < nf ? (int)pcm[i * ch + c] : 0; };
    o.clear(); o.reserve((nf / porB + 1) * bloque);
    for (size_t ini = 0; ini < nf; ini += porB)
    {
        for (int c = 0; c < ch; c++) { pred[c] = m(ini, c); o.push_back(pred[c] & 255); o.push_back(pred[c] >> 8 & 255); o.push_back(ind[c]); o.push_back(0); }
        for (size_t g = 1; g < porB; g += 8) for (int c = 0; c < ch; c++) for (int j = 0; j < 8; j += 2)
        {
            int byte = 0;
            for (int h = 0; h < 2; h++)
            {
                int delta = m(ini + g + j + h, c) - pred[c], paso = PASOS[ind[c]], nib = std::min(7, abs(delta) * 4 / paso) + (delta < 0 ? 8 : 0), dif = (2 * (nib & 7) + 1) * (nib & 8 ? -1 : 1);
                pred[c] = std::max(-32768, std::min(32767, pred[c] + paso * dif / 8)); ind[c] = std::max(0, std::min(88, ind[c] + INDICES[nib])); byte |= nib << (4 * h);
            }
            o.push_back(byte);
        }
    }
}
bool sonidos(const std::string& datos, const std::string& destino, Avance avance, void* ctx, std::string& error)
{
    struct S { std::string base, ruta, nombre; int64_t pid; uint64_t off, tam; };
    std::vector<S> L;
    for (int a = 0; a < 8; a++)
    {
        Archivo A; if (!abre(datos, ARCHIVOS[a], A)) { error = std::string("no puedo leer ") + ARCHIVOS[a]; return false; }
        for (auto& o : A.o) if (o.clase == 83)
        {
            Lector r(A.b.data(), o.p + o.tam, o.p); S s; s.base = A.nombre.substr(0, A.nombre.find('.')); s.pid = o.pid; s.nombre = r.cad();
            r.salta(20); r.u8(); r.alinea(); r.i32(); r.salta(3); r.alinea(); s.ruta = r.cad(); s.off = r.i64(); s.tam = r.i64(); if (!r.ok) { error = "sonido ilegible"; return false; }
            L.push_back(s);
        }
    }
    std::map<uint32_t, Ajuste> cache; int hechos = 0;
    for (auto& s : L)
    {
        if (avance && !avance(ctx, "Sonidos", hechos++, L.size())) { error = "cancelado"; return false; }
        Bytes d; if (!lee_trozo(datos + "/" + s.ruta, s.off, s.tam, d)) { error = "falta " + s.ruta; return false; }
        Lector r(d.data(), d.size()); if (d.size() < 60 || memcmp(d.data(), "FSB5", 4)) { error = "sonido sin FSB5: " + s.nombre; return false; }
        r.p = 4; uint32_t ver = r.u32(), num = r.u32(), ncab = r.u32(), nnom = r.u32(); r.u32(); uint32_t modo = r.u32(); if (ver != 1 || num < 1 || modo != 15) { error = "sonido en otro formato: " + s.nombre; return false; }
        r.p = 60; uint64_t v = (uint64_t)r.i64(); static const int HZ[] = { 4000,8000,11000,11025,16000,22050,24000,32000,44100,48000 };
        int sig = v & 1, hz = HZ[std::min<int>(v >> 1 & 15, 9)], ch = (v >> 5 & 1) + 1; uint64_t off = (v >> 6 & 0x0FFFFFFF) * 16; size_t muestras = v >> 34; uint32_t crc = 0;
        while (sig && r.ok) { uint32_t c = r.u32(); sig = c & 1; uint32_t tam = c >> 1 & 0xFFFFFF, tipo = c >> 25; size_t fin = r.p + tam; if (tipo == 11) crc = r.u32(); else if (tipo == 2) hz = r.u32(); else if (tipo == 1) ch = r.u8(); r.p = fin; }
        size_t ini = 60 + ncab + nnom + off, fin = d.size(); if (!r.ok || ini > fin || ch > 2) { error = "sonido ilegible: " + s.nombre; return false; }
        if (!cache.count(crc) && !ajuste(crc, cache[crc])) { error = "ajuste de sonido desconocido: " + s.nombre; return false; }
        std::vector<int16_t> pcm; if (!decodifica(&d[ini], fin - ini, ch, hz, cache[crc], muestras, pcm)) { error = "no puedo decodificar " + s.nombre; return false; }
        Bytes o; adpcm(pcm, ch, muestras, o);
        uint32_t cab[6]; memcpy(cab, "ASND", 4); cab[1] = hz; cab[2] = ch; cab[3] = muestras; cab[4] = 1024; cab[5] = o.size();
        if (!escribe(destino + "/son/" + s.base + "_" + std::to_string(s.pid) + ".snd", cab, 24, o.data(), o.size())) { error = "no puedo escribir un sonido (¿espacio libre?)"; return false; }
    }
    return true;
}
}
