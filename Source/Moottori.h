#pragma once
// Pallomeren moottori: enintään kuusi palloa (FM-operaattoria), jotka roikkuvat toisissaan tai kelluvat vedessä.
// Ei JUCEa. Kaksi moodia: hifi (4x ylinäytteistys, liukuvat verhot) ja vanha (oma kiinteä taajuus, porrastettu vaihe,
// verho ja muunnin, kuten 80-luvun FM-piireissä).
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>
#include "ElavaMeri.h"
#if defined (__SSE2__) || defined (_M_X64) || defined (_M_AMD64)
 #include <emmintrin.h>
 #define PM_SSE2 1
#endif

namespace pm
{
constexpr int kPalloja = 6, kAania = 12, kVaralla = 6, kLohko = 16, kYli = 4, kIso = kLohko * kYli;
constexpr double kPi = 3.14159265358979323846;

// Taajuussuhteet. Järjestys on pysyvä: uudet lisätään loppuun.
inline const std::vector<double>& suhteet() { static const std::vector<double> v { 0.25, 0.5, 1, 1.41, 1.5, 2, 2.76, 3, 3.5, 4, 5, 5.4, 6, 7, 8, 9, 10, 11, 12, 13, 14, 16 }; return v; }
enum Aalto { aSini, aPuoli, aItseis, aKaksois, aKantti, aSaha, aKolmio, aKohina, aCount };
inline const char* aaltoNimi (int i) { static const char* n[aCount] = { "Sini", "Puolisini", "Itseisarvo", "Kaksoissini", "Kantti", "Saha", "Kolmio", "Kohina" }; return n[std::clamp (i, 0, aCount - 1)]; }

inline double sini (double x)      // x kierroksina; virhe noin 1e-7
{
    x -= (double) (int64_t) x; if (x < 0) x += 1.0; x = x > 0.75 ? x - 1.0 : x > 0.25 ? 0.5 - x : x;
    const double t = x * 2 * kPi, q = t * t; return t * (1 + q * (-1.6666666666e-1 + q * (8.3333333e-3 + q * (-1.98412698e-4 + q * (2.7557319e-6 - q * 2.50521e-8)))));
}
inline float sinif (float x)     // sama vektoroituvassa muodossa, |x| < 1e6
{
    x -= (float) (int) x; x += x < 0 ? 1.0f : 0.0f; const float a = 0.5f - x; const float y = x > 0.25f && x <= 0.75f ? a : x > 0.75f ? x - 1.0f : x;
    const float t = y * 6.28318530718f, q = t * t; return t * (1.0f + q * (-1.6666666e-1f + q * (8.3333310e-3f + q * (-1.9840874e-4f + q * (2.7525562e-6f - q * 2.3889859e-8f)))));
}
inline double hajautus (int64_t i) { uint64_t z = (uint64_t) i * 0x9E3779B97F4A7C15ull + 0x1234567ull; z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27)) * 0x94D049BB133111EBull; return (double) ((z ^ (z >> 31)) >> 12) * (2.0 / 4503599627370496.0) - 1.0; }
// Pallon aaltomuoto, x kierroksina (kohina tarvitsee myös kierroslaskurin c). Tasajännite poistettu.
inline double aalto (int w, double x, int64_t c = 0)
{
    if (w == aSini) return sini (x);
    const double s = sini (x);
    switch (w)
    {
        case aPuoli:   return 1.45 * ((s > 0 ? s : 0.0) - 0.31831);
        case aItseis:  return 1.6 * (std::abs (s) - 0.63662);
        case aKaksois: { double y = x - std::floor (x); return y < 0.5 ? 1.15 * sini (2 * y) : 0.0; }
        case aKantti:  return 3.2 * s / std::sqrt (1 + 9.24 * s * s);
        case aSaha:    return sini (x + 0.16 * sini (x + 0.05 * s));
        case aKolmio:  { double y = x - std::floor (x); return y < 0.25 ? 4 * y : y < 0.75 ? 2 - 4 * y : 4 * y - 4; }
        case aKohina:  { const double y = x * 8, f = std::floor (y); const auto i = (int64_t) f + c * 8; const double a = hajautus (i), b = hajautus (i + 1), t = y - f; return a + (b - a) * t; }
        default:       return s;
    }
}

// Sama aalto lohkoina, kun pallo ei kuuntele itseään: x on vaihe modulaation kanssa, u lähtö. Tulos on bitilleen sama kuin aalto ().
#if PM_SSE2
inline __m128d sini2 (__m128d x)
{
    const __m128d yksi = _mm_set1_pd (1.0);
    x = _mm_sub_pd (x, _mm_cvtepi32_pd (_mm_cvttpd_epi32 (x))); x = _mm_add_pd (x, _mm_and_pd (_mm_cmplt_pd (x, _mm_setzero_pd()), yksi));
    const __m128d yla = _mm_cmpgt_pd (x, _mm_set1_pd (0.75)), keski = _mm_andnot_pd (yla, _mm_cmpgt_pd (x, _mm_set1_pd (0.25)));
    x = _mm_or_pd (_mm_or_pd (_mm_and_pd (yla, _mm_sub_pd (x, yksi)), _mm_and_pd (keski, _mm_sub_pd (_mm_set1_pd (0.5), x))), _mm_andnot_pd (_mm_or_pd (yla, keski), x));
    const __m128d t = _mm_mul_pd (_mm_mul_pd (x, _mm_set1_pd (2.0)), _mm_set1_pd (kPi)), q = _mm_mul_pd (t, t);
    __m128d s = _mm_sub_pd (_mm_set1_pd (2.7557319e-6), _mm_mul_pd (q, _mm_set1_pd (2.50521e-8)));
    for (double k : { -1.98412698e-4, 8.3333333e-3, -1.6666666666e-1, 1.0 }) s = _mm_add_pd (_mm_set1_pd (k), _mm_mul_pd (q, s));
    return _mm_mul_pd (t, s);
}
#endif
inline void aaltoLohko (int w, const double* x, const int64_t* c, double* u, int N)
{
    if (w == aKohina)
    {
        int64_t i0 = 0; double a = hajautus (0), b = hajautus (1);      // naapurinäytteet ovat yleensä saman arpaparin välissä
        for (int n = 0; n < N; ++n)
        {
            const double y = x[n] * 8, f = std::floor (y); const auto i = (int64_t) f + c[n] * 8;
            if (i != i0) { a = i == i0 + 1 ? b : hajautus (i); b = hajautus (i + 1); i0 = i; }
            const double t = y - f; u[n] = a + (b - a) * t;
        }
        return;
    }
    int n = 0;
#if PM_SSE2
    const auto aja = [&] (auto f) { for (; n + 2 <= N; n += 2) { const __m128d v = _mm_loadu_pd (x + n); _mm_storeu_pd (u + n, f (v)); } };
    const auto k = [] (double v) { return _mm_set1_pd (v); };
    switch (w)
    {
        case aSini:   aja ([&] (__m128d v) { return sini2 (v); }); break;
        case aPuoli:  aja ([&] (__m128d v) { return _mm_mul_pd (k (1.45), _mm_sub_pd (_mm_max_pd (sini2 (v), _mm_setzero_pd()), k (0.31831))); }); break;
        case aItseis: aja ([&] (__m128d v) { return _mm_mul_pd (k (1.6), _mm_sub_pd (_mm_andnot_pd (k (-0.0), sini2 (v)), k (0.63662))); }); break;
        case aKantti: aja ([&] (__m128d v) { const __m128d s = sini2 (v); return _mm_div_pd (_mm_mul_pd (k (3.2), s), _mm_sqrt_pd (_mm_add_pd (k (1), _mm_mul_pd (_mm_mul_pd (k (9.24), s), s)))); }); break;
        case aSaha:   aja ([&] (__m128d v) { const __m128d s = sini2 (_mm_add_pd (v, _mm_mul_pd (k (0.05), sini2 (v)))); return sini2 (_mm_add_pd (v, _mm_mul_pd (k (0.16), s))); }); break;
        default: break;
    }
#endif
    for (; n < N; ++n) u[n] = aalto (w, x[n], c[n]);
}

struct Asento { double maa = 0.5, kes = 0.6, ros = 0; };          // määrä (vedessä taso), kesto, rosoisuus
struct Pallo { bool on = false; int emo = -1; double suhde = 1; int aalto = 0; double pan = 0; Asento a; };
struct Param
{
    std::array<Pallo, kPalloja> p;
    double kirkkaus = 0.5, isku = 0, metalli = 0, elavyys = 0.2, kosketus = 0.5, parvi = 0;
    double vuovesi = 0, vuoHz = 0.2, alku = 0, paasto = 0.35, liuku = 0, taso = 0.5; double vuoJakso = 0;   // vuovesi = liikkeen määrä; vuoJakso > 0: neljäsosia
    int liike = 0; double meri = 0, pinta = 0;
    bool mono = false, vanha = false; double kuluma = 0.35, lisays = 0;                                      // lisays: pyörä ja jälkikosketus 0..1
};

inline double maaraIndeksi (double maa, double suhde) { return std::pow (std::clamp (maa, 0.0, 1.0), 1.7) * 7.0 * std::min (1.0, 3.2 / std::sqrt (suhde)) ; }
inline double kirkkausKerroin (double k) { return std::pow (k > 0.5 ? 3.2 : 8.0, (k - 0.5) * 2); }
// Kesto yhdellä säätimellä: vasemmalla napsahdus, keskellä pitkä hiipuma, oikealla pito ja hitaasti nouseva alku.
inline double verho (double k, double t)
{
    const double A = k <= 0.6 ? 0.0012 : 0.0012 + std::pow ((k - 0.6) / 0.4, 2.0) * 4.0, T = 0.015 * std::pow (600.0, std::min (k, 0.75) / 0.6), pito = std::clamp ((k - 0.55) / 0.12, 0.0, 1.0);
    if (t < A) { const double x = t / A; return k <= 0.6 ? x : x * (2 - x); }
    return pito + (1 - pito) * std::exp (-(t - A) / T);
}
inline double metalliSuhde (int i, double m) { static const double d[kPalloja] = { 0.031, 0.083, -0.061, 0.137, 0.19, -0.11 }; return 1 + m * d[i]; }
// Pallon todellinen emo: sammuneet ohitetaan ja silmukka katkeaa veteen (-1).
inline int emo (const std::array<Pallo, kPalloja>& p, int i)
{
    int e = p[(size_t) i].emo; for (int n = 0; n < kPalloja && e >= 0 && e < kPalloja && ! p[(size_t) e].on; ++n) e = p[(size_t) e].emo;
    if (e < 0 || e >= kPalloja || e == i || ! p[(size_t) e].on) return -1;
    int k = e; for (int n = 0; n <= kPalloja; ++n) { if (k == i) return -1; k = p[(size_t) k].emo; if (k < 0 || k >= kPalloja) return e; }
    return i > e ? e : -1;
}

class Moottori
{
public:
    void prepare (double f)
    {
        poljin = false; taive = viimeHz = 0; laskuri = 0; hehkut = {}; nHehku = {};
        fs = f; for (auto& v : v_) v = {};
        float s = 0; const int N = (int) fir.size(); for (int i = 0; i < N; ++i) { const double x = i - (N - 1) * 0.5, w = 0.42 + 0.5 * std::cos (2 * kPi * x / (N + 1)) + 0.08 * std::cos (4 * kPi * x / (N + 1)); const double c = 0.21; fir[(size_t) i] = (float) (w * (std::abs (x) < 1e-9 ? c : std::sin (kPi * c * x) / (kPi * x))); s += fir[(size_t) i]; } for (auto& x : fir) x /= s;
        for (auto& h : histL) h = 0; for (auto& h : histR) h = 0; hp = 0; ulos = kLohko; liike.nollaa(); meri = {}; pyory = 0; chipN = 0; chipI = 0; nyt = {}; lp1 = lp2 = {}; dcX = dcY = {}; soitto.clear(); soitto.reserve (40); pala = 0;
    }
    void set (const Param& q) { p = q; jarjesta(); }
    void bend (double st) { taive = st; }
    void noteOn (int n, double vel)
    {
        liike.isku (std::clamp (vel, 0.0, 1.0), p.liike); soitto.push_back (n); if (soitto.size() > 32) soitto.erase (soitto.begin());
        if (p.mono) for (auto& v : v_) if (v.on && ! v.irti) { v.jaa = false; v.nuotti = n; v.vel = std::clamp (vel, 0.0, 1.0); if (! pitoinen) v.t = 0; return; }        // legato: vain sävel vaihtuu, hiipuvat äänet lyövät uudestaan
        if (p.mono) for (auto& v : v_) if (v.on) v.nopea = true;
        int elossa = 0; for (auto& v : v_) if (v.on && ! v.nopea) ++elossa;
        if (elossa >= kAania) { Aani* o = nullptr; for (auto& v : v_) if (v.on && ! v.nopea && (! o || (v.irti && ! o->irti) || (v.irti == o->irti && v.jarj < o->jarj))) o = &v; if (o) o->nopea = true; }
        Aani* u = nullptr; for (auto& v : v_) if (! v.on) { u = &v; break; } if (! u) { u = &v_[0]; for (auto& v : v_) if (v.g < u->g) u = &v; }
        *u = {}; u->on = true; u->nuotti = n; u->vel = std::clamp (vel, 0.0, 1.0); u->jarj = ++laskuri; u->hz = p.liuku > 0.001 && viimeHz > 0 ? viimeHz : hz (n); u->arpa = (int64_t) laskuri * 131;
        for (int i = 0; i < kPalloja; ++i) u->s[1][(size_t) i].ph = 0.5 + 0.5 * hajautus (u->arpa + i);       // parven toinen puolisko alkaa omasta vaiheestaan
    }
    void noteOff (int n)
    {
        const auto key = std::find (soitto.begin(), soitto.end(), n);
        if (key != soitto.end()) soitto.erase (key);
        if (p.mono && ! soitto.empty())
        {
            for (auto& v : v_) if (v.on && ! v.irti) v.nuotti = soitto.back();
            return;
        }
        // Päällekkäiset saman sävelen iskut vapautetaan saapumisjärjestyksessä.
        Aani* first = nullptr;
        for (auto& v : v_)
            if (v.on && ! v.irti && ! v.jaa && ! v.nopea && v.nuotti == n &&
                (! first || v.jarj < first->jarj)) first = &v;
        if (first) { first->jaa = poljin; first->irti = ! poljin; }
    }
    void pedaali (bool b) { poljin = b; if (! b) for (auto& v : v_) if (v.jaa) { v.irti = true; v.jaa = false; } }
    void kaikkiPois() { soitto.clear(); poljin = false; for (auto& v : v_) if (v.on) { v.irti = true; v.jaa = false; } }
    int soivia() const { int n = 0; for (auto& v : v_) n += v.on && ! v.nopea; return n; }
    int nuotit (int* n, int maks) const { int k = 0; for (auto& v : v_) if (v.on && ! v.irti && k < maks) n[k++] = v.nuotti; std::sort (n, n + k); return k; }

    void process (float* L, float* R, int n, double bpm = 120, bool kello = false, double ppq = 0)
    {
        const double vuoF = p.vuoJakso > 0 ? bpm / 60.0 / p.vuoJakso : p.vuoHz;
        if (p.vuoJakso > 0 && kello) pyory = ppq / p.vuoJakso; vuoNyt = vuoF;
        if (p.vanha != oliVanha) { oliVanha = p.vanha; ulos = kLohko; chipN = chipI = 0; for (auto& h : histL) h = 0; for (auto& h : histR) h = 0; }
        for (int i = 0; i < n; ++i)
        {
            double l, r;
            if (! p.vanha)
            {
                if (ulos >= kLohko) { hifiLohko(); ulos = 0; } l = lohko[0][(size_t) ulos]; r = lohko[1][(size_t) ulos]; ++ulos;
            }
            else vanhaNayte (l, r);
            // tasajännite pois (epäsymmetriset aallot, takaisinkytkentä)
            const double k = 1 - 2 * kPi * 8.0 / fs; double x[2] = { l, r }; for (int c = 0; c < 2; ++c) { dcY[(size_t) c] = x[c] - dcX[(size_t) c] + k * dcY[(size_t) c]; dcX[(size_t) c] = x[c]; }
            L[i] = (float) dcY[0]; R[i] = (float) dcY[1]; pyory += vuoF / fs;
        }
    }
    double hehku (int i) const { return nHehku[(size_t) i]; }
    const ElavaMeri& maisema() const { return meri; }
    const Liike& liikkeet() const { return liike; }

private:
    struct Op { double ph = 0, z = 0, z1 = 0, g = 0; int64_t c = 0; };
    struct Aani { bool on = false, irti = false, nopea = false, jaa = false; int nuotti = 0; double vel = 0, t = 0, g = 0, hz = 0, irtiT = 0; long jarj = 0; int64_t arpa = 0; bool uusi = true; std::array<std::array<Op, kPalloja>, 2> s; };
    struct Jono { int i, emo, w; bool vesi; double suora, fm, inc[2], g0, dg, fb, pL[2], pR[2]; };

    static double hz (double n) { return 440.0 * std::pow (2.0, (n - 69) / 12.0); }
    void jarjesta()
    {
        nJono = 0; pitoinen = false; double s = 0; for (int i = 0; i < kPalloja; ++i) emot[(size_t) i] = p.p[(size_t) i].on ? emo (p.p, i) : -2;
        auto lisaa = [&] (auto& itse, int e, int syv) -> void { if (syv > kPalloja) return; for (int i = 0; i < kPalloja; ++i) if (emot[(size_t) i] == e) { itse (itse, i, syv + 1); if (nJono < kPalloja) jono[(size_t) nJono++] = i; } };
        lisaa (lisaa, -1, 0); lapsia = {}; for (int i = 0; i < kPalloja; ++i) if (emot[(size_t) i] >= 0) lapsia[(size_t) emot[(size_t) i]] = true; for (int i = 0; i < kPalloja; ++i) if (emot[(size_t) i] == -1) { s += std::pow (p.p[(size_t) i].a.maa, 1.5); pitoinen = pitoinen || p.p[(size_t) i].a.kes >= 0.6; }
        for (size_t i = 0; i < kPalloja; ++i)
            if (emot[i] == -2) meri.k[i] = {};
        for (int n = nJono; n-- > 0;)
        {
            const int i = jono[(size_t) n];
            meri.koti (i, emot[i], p.p[i]);
        }
        normi = 0.30 / std::sqrt (std::max (1.0, s));
    }
    // Yhden äänen N näytettä taajuudella f, summataan puskureihin A ja B
    void soita (Aani& v, double f, int N, float* A, float* B)
    {
        const double dt = N / f, kohde = hz (v.nuotti);
        if (p.liuku > 0.001) v.hz *= std::pow (kohde / v.hz, 1 - std::exp (-dt / (0.004 * std::pow (150.0, p.liuku)))); else v.hz = kohde;
        viimeHz = v.hz; const double perus = v.hz * std::pow (2.0, taive / 12.0), t1 = v.t + dt; const int osia = p.parvi > 0.004 ? 2 : 1; const double cent = p.parvi * p.parvi * 22 + p.parvi * 3;
        const double lev = std::min (1.0, p.parvi * 2.5) * 0.85, vel = 1 - p.kosketus + p.kosketus * (0.25 + 1.15 * v.vel), amp = 1 - 0.7 * p.kosketus * (1 - v.vel), k0 = kirkkausKerroin (p.kirkkaus);
        const double korkea = std::pow (std::min (1.0, 520.0 / perus), 0.6), potku = p.isku * 3.2 * (0.3 + 0.7 * v.vel) * std::exp (-t1 / 0.045);
        std::array<Jono, kPalloja> j; 
        for (int n = 0; n < nJono; ++n)
        {
            const int i = jono[(size_t) n]; const auto& q = p.p[(size_t) i]; auto& J = j[(size_t) n]; J.i = i; J.emo = emot[(size_t) i]; J.vesi = J.emo < 0; J.w = q.aalto;
            const double oma = hajautus (v.arpa + 7 * i), hidas = sini (t1 * (0.31 + 0.13 * i) + oma), vuo = liike.s[(size_t) i], kes = std::clamp (q.a.kes + 0.03 * p.elavyys * oma, 0.0, 1.0), e = verho (kes, t1);
            const double sd = q.suhde * (J.vesi ? 1.0 : metalliSuhde (i, p.metalli)), fq = perus * sd * std::pow (2.0, p.elavyys * (5 * oma + 3 * hidas) / 1200.0);
            for (int o = 0; o < osia; ++o) J.inc[o] = std::min (fq * (osia == 2 ? std::pow (2.0, (o ? 1 : -1) * cent * (1 + 0.25 * oma) / 1200.0) : 1.0) / f, 0.49);
            double g; if (J.vesi) g = std::pow (q.a.maa, 1.5) * e * (1 - p.vuovesi * 0.45 * (1 + vuo)) * amp * normi;
            else g = maaraIndeksi (q.a.maa, q.suhde) * e * k0 * vel * korkea * (1 + potku) * std::max (0.0, 1 + p.vuovesi * 0.9 * vuo) * (1 + 0.25 * p.elavyys * hidas) * (1 + 1.3 * p.lisays) * (1 + 1.6 * p.vuovesi * liike.osuma[(size_t) i]) / (2 * kPi);
            J.fm = 1; J.suora = 0;
            if (! J.vesi)
            {
                const auto& b = meri.k[i];
                if (p.meri > 0)
                {
                    const auto& parent = meri.k[J.emo];
                    const double d = std::hypot (parent.X - b.X, parent.Y - b.Y);
                    const double d0 = std::hypot (parent.x - b.x, parent.y - b.y);
                    g *= std::clamp (1 + p.meri * (d0 - d) / 140, .15, 2.5) * (1 + b.osuma);
                }
                g = std::min (g, 2.4);
                if (p.pinta > 0 && b.syvyys > 0)
                {
                    // Yksi vaihe, kaksi lähtöä. Säilytä myös suora ääni FM-indeksin ollessa nolla.
                    const double t = b.syvyys * kPi * .5;
                    const double direct = .48 * normi * amp * e * std::sqrt (q.a.maa) * std::sin (t);
                    const double fm = g * std::cos (t);
                    g = std::max (direct, fm);
                    J.fm = g > 0 ? fm/g : 0;
                    J.suora = g > 0 ? direct/g : 0;
                }
            }
            auto& s0 = v.s[0][(size_t) i]; if (v.uusi) s0.g = v.t > 0 ? g : 0;
            if (p.vanha) { const double askel = 0.75 + 3.5 * p.kuluma, yla = J.vesi ? normi : 2.4; g = g < yla * 0.0008 ? 0 : yla * std::pow (10.0, std::round (20 * std::log10 (g / yla) / askel) * askel / 20); J.g0 = g; J.dg = 0; } else { J.g0 = s0.g; J.dg = (g - s0.g) / N; }
            s0.g = g; J.fb = q.a.ros * q.a.ros * 0.19 * 1.25; const double pan = std::clamp (q.pan + (J.vesi ? 0.18 * p.elavyys * hidas + 0.5 * p.vuovesi * liike.a[(size_t) i] : 0), -1.0, 1.0);
            for (int o = 0; o < osia; ++o) { const double x = std::clamp (pan + (osia == 2 ? (o ? lev : -lev) : 0), -1.0, 1.0), a = (x + 1) * kPi * 0.25, c = osia == 2 ? 1.0 : std::sqrt (2.0); J.pL[o] = std::cos (a) * c; J.pR[o] = std::sin (a) * c; }
            hehkut[(size_t) i] = std::max (hehkut[(size_t) i], e * v.g * (0.35 + 0.65 * v.vel));
        }
        v.uusi = false;
        const double kohdeG = v.irti || v.nopea ? 0 : 1, tau = v.nopea ? 0.003 : v.irti ? 0.012 * std::pow (260.0, p.paasto) : 0.0012 + std::pow (p.alku, 2.5) * 1.6, kg = 1 - std::exp (-1 / (f * tau));
        const int bitit = (int) std::lround (12 - 5 * p.kuluma); const double aB = (double) (1 << bitit), vB = p.kuluma > 0.6 ? 512 : 1024;
        std::array<float, kIso> G; for (int x = 0; x < N; ++x) { v.g += (kohdeG - v.g) * kg; G[(size_t) x] = (float) v.g; }
        for (int o = 0; o < osia; ++o)
        {
            // pallo kerrallaan koko lohko: lapset on laskettu ennen emoa, joten vain oma takaisinkytkentä vaatii näytesilmukan
            auto& s = v.s[(size_t) o]; for (int n = 0; n < nJono; ++n) if (! j[(size_t) n].vesi) mod[(size_t) j[(size_t) n].emo].fill (0);
            for (int n = 0; n < nJono; ++n)
            {
                auto& J = j[(size_t) n]; auto& q = s[(size_t) J.i]; auto& M = mod[(size_t) J.i]; const bool lehti = ! lapsia[(size_t) J.i]; if (lehti) M.fill (0);
                if (p.vanha)
                    for (int x = 0; x < N; ++x)
                    {
                        q.ph += J.inc[o]; if (q.ph >= 1) { q.ph -= 1; ++q.c; } const double ta = J.vesi ? normi : 2.4, fp = std::floor ((q.ph + M[(size_t) x] + J.fb * (q.z + q.z1)) * vB) / vB;
                        const double y = std::round (aalto (J.w, fp, q.c) * (J.g0 / ta) * aB) / aB * ta; q.z1 = q.z; q.z = J.g0 > 1e-9 ? y / J.g0 : 0; Y[(size_t) x] = (float) y;
                    }
                else if (J.w == aSini && J.fb < 1e-6)
                {
                    const double p0 = q.ph, inc = J.inc[o]; const float g0 = (float) J.g0, dg = (float) J.dg; const float* m = M.data(); float* y = Y.data();
                    for (int x = 0; x < N; ++x) { const double f0 = p0 + inc * (x + 1); y[x] = (float) (f0 - (double) (int) f0) + m[x]; }
                    for (int x = 0; x < N; ++x) y[x] = sinif (y[x]) * (g0 + dg * (float) x);
                    q.ph = p0 + inc * N; const int64_t k = (int64_t) q.ph; q.ph -= (double) k; q.c += k; q.z = q.z1 = 0;
                }
                else if (J.fb == 0)
                {
                    std::array<double, kIso> v, u; std::array<int64_t, kIso> c; double ph = q.ph; int64_t cc = q.c; const double inc = J.inc[o];
                    for (int x = 0; x < N; ++x) { ph += inc; if (ph >= 1) { ph -= 1; ++cc; } v[(size_t) x] = ph + M[(size_t) x]; c[(size_t) x] = cc; }
                    aaltoLohko (J.w, v.data(), c.data(), u.data(), N); q.ph = ph; q.c = cc; q.z1 = N > 1 ? u[(size_t) N - 2] : q.z; q.z = u[(size_t) N - 1];
                    for (int x = 0; x < N; ++x) Y[(size_t) x] = (float) (u[(size_t) x] * (J.g0 + J.dg * x));
                }
                else
                    for (int x = 0; x < N; ++x)
                    {
                        q.ph += J.inc[o]; if (q.ph >= 1) { q.ph -= 1; ++q.c; } const double u = aalto (J.w, q.ph + M[(size_t) x] + J.fb * (q.z + q.z1), q.c);
                        q.z1 = q.z; q.z = u; Y[(size_t) x] = (float) (u * (J.g0 + J.dg * x));
                    }
                const float* y = Y.data();
                if (J.vesi) { const float a = (float) J.pL[o], b = (float) J.pR[o]; const float* g = G.data(); for (int x = 0; x < N; ++x) { A[x] += y[x] * g[x] * a; B[x] += y[x] * g[x] * b; } }
                else { float* m = mod[(size_t) J.emo].data(); for (int x = 0; x < N; ++x) m[x] += y[x] * (float) J.fm;
                    if (J.suora > 0) for (int x = 0; x < N; ++x)
                    {
                        const float z = y[x] * G[(size_t) x] * (float) J.suora;
                        A[x] += z * (float) J.pL[o]; B[x] += z * (float) J.pR[o];
                    }
                }
            }
        }
        v.t = t1; if (v.irti || v.nopea) { if (v.g < 2e-5) v.on = false; }
        else if (t1 > 0.5) { double e = 0; for (int n = 0; n < nJono; ++n) if (j[(size_t) n].vesi) e = std::max (e, v.s[0][(size_t) j[(size_t) n].i].g); // Nollataso voi olla tilapäinen A/B-morfauksen tai automaation aikana.
            if (e < 1e-6 && ! p.mono && nJono > 0)
            {
                bool ended = true;
                for (int n = 0; n < nJono; ++n)
                    if (verho (std::clamp (p.p[(size_t) j[(size_t) n].i].a.kes + 0.03 * p.elavyys, 0.0, 1.0), t1) >= 1e-6) ended = false;
                if (ended) v.on = false;
            } }
    }
    void kaikki (double f, int N, float* A, float* B)
    {
        std::fill (A, A + N, 0.0f); std::fill (B, B + N, 0.0f); hehkut = {};
        { std::array<Liike::Pallo, kPalloja> q; for (size_t i = 0; i < kPalloja; ++i) { const auto& b = p.p[i]; q[i].on = b.on; q[i].emo = emot[i]; q[i].suhde = b.suhde; q[i].x = b.a.kes; } for (size_t i = 0; i < kPalloja; ++i) if (emot[i] >= 0) q[i].x += 0.4 * (p.p[(size_t) emot[i]].a.kes - 0.5); liike.aja (p.liike, N / f, vuoNyt, pyory, q, p.meri > 0); }
        if (p.meri > 0 || p.pinta > 0)
            meri.aja (N / f, p.meri, p.pinta, p.vuovesi, liike);
        for (auto& v : v_) if (v.on) soita (v, f, N, A, B);
        for (size_t i = 0; i < kPalloja; ++i) nHehku[i] += (hehkut[i] - nHehku[i]) * (hehkut[i] > nHehku[i] ? 0.5 : 0.05);
        const float ta = (float) (p.taso * p.taso * 2.0); for (int i = 0; i < N; ++i) { A[i] *= ta; B[i] *= ta; }
    }
    void hifiLohko()
    {
        constexpr int N = kLohko * kYli; std::array<float, N> A, B; kaikki (fs * kYli, N, A.data(), B.data()); const int K = (int) fir.size();
        for (int i = 0; i < N; ++i)
        {
            histL[(size_t) hp] = histL[(size_t) (hp + K)] = A[(size_t) i]; histR[(size_t) hp] = histR[(size_t) (hp + K)] = B[(size_t) i]; hp = (hp + 1) % K;
            if (i % kYli == kYli - 1) { float l = 0, r = 0; const float *a = &histL[(size_t) hp], *b = &histR[(size_t) hp]; for (int k = 0; k < K; ++k) { l += fir[(size_t) k] * a[k]; r += fir[(size_t) k] * b[k]; } lohko[0][(size_t) (i / kYli)] = l; lohko[1][(size_t) (i / kYli)] = r; }
        }
    }
    void vanhaNayte (double& l, double& r)
    {
        const double cf = 49716.0 * std::pow (0.22, p.kuluma), st = cf / fs; double loput = st, sl = 0, sr = 0;      // pidetään arvo, reuna painotetaan näytteen sisällä
        while (loput > 1 - pala) { const double osa = (1 - pala) / st; sl += nyt[0] * osa; sr += nyt[1] * osa; loput -= 1 - pala; pala = 0;
            if (chipI >= chipN) { kaikki (cf, kLohko, chip[0].data(), chip[1].data()); chipN = kLohko; chipI = 0; }
            // muunnin: karkea askel ja nollakohdan porras (YM2612:n "tikapuut")
            const double Q = (double) (1 << (int) std::lround (11 - 3.5 * p.kuluma)); for (int c = 0; c < 2; ++c) { const double x = std::clamp ((double) chip[(size_t) c][(size_t) chipI], -1.5, 1.5) * Q, y = std::round (x); nyt[(size_t) c] = (y + (y > 0 ? 0.9 : y < 0 ? -0.9 : 0.0)) / Q; } ++chipI; }
        sl += nyt[0] * loput / st; sr += nyt[1] * loput / st; pala += loput;
        const double k = 1 - std::exp (-2 * kPi * std::min (0.45, cf * 0.42 / fs)); lp1[0] += k * (sl - lp1[0]); lp1[1] += k * (sr - lp1[1]); lp2[0] += k * (lp1[0] - lp2[0]); lp2[1] += k * (lp1[1] - lp2[1]); l = lp2[0]; r = lp2[1];
    }

    double fs = 48000, taive = 0, viimeHz = 0, pyory = 0, normi = 0.3, pala = 0; Param p; long laskuri = 0; bool pitoinen = false, oliVanha = false, poljin = false;
    std::array<Aani, kAania + kVaralla> v_; std::vector<int> soitto; std::array<int, kPalloja> emot {}, jono {}; int nJono = 0;
    std::array<float, 96> fir {}; std::array<float, 192> histL {}, histR {}; int hp = 0, ulos = kLohko, chipN = 0, chipI = 0;
    std::array<std::array<float, kLohko>, 2> lohko {}, chip {}; std::array<std::array<float, kIso>, kPalloja> mod {}; std::array<float, kIso> Y {}; std::array<bool, kPalloja> lapsia {}; Liike liike; ElavaMeri meri; double vuoNyt = 0; std::array<double, 2> nyt {}, lp1 {}, lp2 {}, dcX {}, dcY {}; std::array<double, kPalloja> hehkut {}, nHehku {};
};
} // namespace pm
