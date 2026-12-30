#pragma once
// Pallojen liike: pieni fysiikkamalli, jonka tila ON soundi ja kuva. Säännöt, joilla se pysyy musikaalisena:
//   1. liike ei koskaan muuta säveltasoa, vain etäisyyttä (sointi, taso) ja sivusuuntaa (panorointi)
//   2. s ja a pysyvät välillä -1..1 ja palaavat kotiin (jousi) tai kiertävät sen ympärillä
//   3. perusnopeus on yksi luku, jonka voi lukita tahtiin; pallojen omat nopeudet ovat sen yksinkertaisia suhteita
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace pm
{
enum LiikeLaji { lVuorovesi, lJousi, lHeiluri, lKiertorata, lAallokko, lBiljardi, lCount };      // järjestys pysyvä
inline const char* liikeNimi (int i) { static const char* n[lCount] = { "Vuorovesi", "Jousi", "Heiluri", "Kiertorata", "Aallokko", "Biljardi" }; return n[std::clamp (i, 0, lCount - 1)]; }
inline const char* liikeOhje (int i)
{
    static const char* n[lCount] = { "Tasainen keinunta, pallot hieman eri vaiheissa.", "Jokainen isku sysää palloja, ja ne värähtelevät takaisin paikoilleen.", "Langat kytkevät pallot toisiinsa: heilahdus siirtyy pallolta toiselle, eikä kuvio toistu täysin.",
        "Pallot kiertävät soikeaa rataa. Lähin kohta soi kirkkaimmin, ja eri kierrosajat tekevät polyrytmin.", "Aalto kulkee merellä vasemmalta oikealle ja nostaa palloja vuorollaan.", "Pallot kimpoilevat toisistaan. Jokainen osuma on pieni kirkas isku." };
    return n[std::clamp (i, 0, lCount - 1)];
}
class Liike
{
public:
    static constexpr int N = 6;
    std::array<double, N> s {}, a {}, osuma {};      // s: etäisyys (+ = lähemmäs), a: sivulle, osuma: törmäyksen jälkihehku
    struct Pallo { bool on = false; int emo = -1; double x = 0.5, suhde = 1; };

    void nollaa() { *this = {}; for (int i = 0; i < N; ++i) { const double k = 1.1 + 2.399 * i; px[(size_t) i] = 0.62 * std::cos (k); py[(size_t) i] = 0.62 * std::sin (k); vx[(size_t) i] = std::cos (2.1 * k + 1); vy[(size_t) i] = std::sin (2.1 * k + 1); s[(size_t) i] = 0; } }
    // pienet pallot ovat kevyitä ja nopeita
    static double kerroin (double suhde) { return suhde < 0.75 ? 0.5 : suhde < 1.45 ? 1 : suhde < 2.9 ? 1.5 : suhde < 6.5 ? 2 : 3; }
    void isku (double vel, int laji)
    {
        ++iskuja; const double v = 0.35 + 0.65 * vel;
        for (int i = 0; i < N; ++i)
        {
            const double sg = ((iskuja * 5 + i * 3) % 7) < 4 ? 1 : -1;
            if (laji == lJousi) { vx[(size_t) i] += v * 1.05; vy[(size_t) i] += sg * v * 0.7; } else if (laji == lHeiluri) { vx[(size_t) i] += v * (i % 2 ? 0.8 : 0.5); vy[(size_t) i] += sg * 0.3 * v; } else if (laji == lBiljardi) vauhti = std::min (2.2, vauhti + v);
        }
    }
    // kierros = kuljettu matka kierroksina (jatkuva), hz = kierroksia sekunnissa
    void aja (int laji, double dt, double hz, double kierros, const std::array<Pallo, N>& p, bool maisema = false)
    {
        const double w = 2 * 3.14159265358979 * std::min (hz, 20.0); if (laji != viime) { nollaa(); viime = laji; }
        for (int i = 0; i < N; ++i) osuma[(size_t) i] *= std::exp (-dt / 0.09);
        if (laji == lBiljardi) { biljardi (dt, hz, p, maisema); return; }
        for (int i = 0; i < N; ++i)
        {
            const auto I = (size_t) i; const double k = kerroin (p[I].suhde), ph = 2 * 3.14159265358979;
            switch (laji)
            {
                case lVuorovesi:  s[I] = std::sin (ph * (kierros + i * 0.27)); a[I] = 0.6 * std::cos (ph * (kierros * 0.5 + i * 0.31)); break;
                case lKiertorata: { const double e = 0.6, M = ph * (kierros * k + i * 0.17); double E = M + e * std::sin (M); for (int n = 0; n < 4; ++n) E -= (E - e * std::sin (E) - M) / (1 - e * std::cos (E)); s[I] = std::cos (E); a[I] = std::sin (E); break; }
                case lAallokko:   { const double x = p[I].x; s[I] = 0.7 * std::sin (ph * (kierros - x * 1.1)) + 0.3 * std::sin (ph * (2 * kierros - x * 2.3)); a[I] = 0.6 * std::cos (ph * (kierros - x * 1.1)); break; }
                case lJousi:      { const double o = w * k; vx[I] += dt * (-o * px[I] - 0.16 * o * vx[I]); px[I] += dt * o * vx[I]; const double q = o * 0.75; vy[I] += dt * (-q * py[I] - 0.16 * q * vy[I]); py[I] += dt * q * vy[I]; s[I] = pehmea (px[I]); a[I] = pehmea (py[I]); break; }
                case lHeiluri:    // van der Pol: pysyy itsestään liikkeessä mutta rajattuna; lanka vetää kohti emon asentoa
                {   const double o = w * k, e = p[I].emo >= 0 ? px[(size_t) p[I].emo] : 0.0, r = px[I] * px[I] + vx[I] * vx[I]; vx[I] += dt * o * (-px[I] + 0.35 * (e - px[I]) - 0.22 * (r / 0.55 - 1) * vx[I]); px[I] += dt * o * vx[I]; vy[I] += dt * o * (-0.6 * py[I] + 0.3 * px[I] - 0.1 * vy[I]); py[I] += dt * o * vy[I]; s[I] = pehmea (px[I]); a[I] = pehmea (py[I]); break; }
                default: break;
            }
        }
        if (laji == lJousi || laji == lHeiluri) for (auto* v : { &px, &py, &vx, &vy }) for (auto& x : *v) x = std::clamp (x, -2.5, 2.5);
    }

private:
    static double pehmea (double x) { return x / std::sqrt (1 + 0.6 * x * x); }
    void biljardi (double dt, double hz, const std::array<Pallo, N>& p, bool maisema = false)
    {
        vauhti += (1 - vauhti) * (1 - std::exp (-dt / 1.2)); const double v = 4 * hz * vauhti, R = 0.30;      // yksi kierros = pöydän päästä päähän ja takaisin
        for (int i = 0; i < N; ++i)
        {
            const auto I = (size_t) i; if (! p[I].on) continue; const double n = std::max (1e-6, std::hypot (vx[I], vy[I])); vx[I] /= n; vy[I] /= n; const double k = 0.75 + 0.25 * kerroin (p[I].suhde);
            px[I] += dt * v * k * vx[I]; py[I] += dt * v * k * vy[I]; if (std::abs (px[I]) > 1) { px[I] = std::copysign (1.0, px[I]); vx[I] = -std::copysign (std::max (0.15, std::abs (vx[I])), px[I]); } if (std::abs (py[I]) > 1) { py[I] = std::copysign (1.0, py[I]); vy[I] = -std::copysign (std::max (0.15, std::abs (vy[I])), py[I]); }
        }
        if (! maisema) for (int i = 0; i < N; ++i) for (int j = i + 1; j < N; ++j)
        {
            const auto I = (size_t) i, J = (size_t) j; if (! p[I].on || ! p[J].on) continue; const double dx = px[J] - px[I], dy = py[J] - py[I], d = std::hypot (dx, dy); if (d >= 2 * R || d < 1e-9) continue;
            const double nx = dx / d, ny = dy / d, u = (vx[I] - vx[J]) * nx + (vy[I] - vy[J]) * ny; if (u <= 0) continue; vx[I] -= u * nx; vy[I] -= u * ny; vx[J] += u * nx; vy[J] += u * ny; osuma[I] = osuma[J] = std::min (1.0, 0.3 + u * 0.5);
        }
        for (size_t i = 0; i < N; ++i) { s[i] = px[i]; a[i] = py[i]; }
    }
    std::array<double, N> px {}, py {}, vx {}, vy {}; double vauhti = 1; int viime = -1; uint32_t iskuja = 0;
};
} // namespace pm
