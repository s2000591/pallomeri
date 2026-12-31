#pragma once
// Parametrien määritykset (yksi lista prosessorille, testeille ja preseteille), tekstimuoto ja arvonta. Ei JUCEa.
#include "Moottori.h"
#include <map>
#include <random>
#include <sstream>
#include <string>

namespace pm
{
struct Maaritys { std::string id, nimi; double lo, hi, def; int laji; };      // laji 0 = liukuva, 1 = lista, 2 = kytkin
using Arvot = std::map<std::string, double>;
constexpr int kJaksoja = 10;
inline double jakso (int i) { static const double j[kJaksoja] = { 0, 32, 16, 8, 4, 2, 1, 0.75, 0.5, 0.25 }; return j[std::clamp (i, 0, kJaksoja - 1)]; }
inline double vuoHz (double x) { return 0.02 * std::pow (600.0, x); }      // 0,02 … 12 Hz
inline std::string pid (int i, const char* m) { return "p" + std::to_string (i + 1) + "_" + m; }

inline const std::vector<Maaritys>& maaritykset()
{
    static const std::vector<Maaritys> v = []
    {
        std::vector<Maaritys> m;
        for (int i = 0; i < kPalloja; ++i)
        {
            const std::string P = "Pallo " + std::to_string (i + 1) + " "; auto l = [&] (const char* id, const char* n, double a, double b, double d, int laji = 0) { m.push_back ({ pid (i, id), P + n, a, b, d, laji }); };
            l ("on", "käytössä", 0, 1, i < 2, 2); l ("emo", "kohde", 0, kPalloja, i == 0 ? 0 : 1, 1); l ("suh", "suhde", 0, (double) suhteet().size() - 1, 2, 1); l ("hie", "hienoviritys", -100, 100, 0); l ("aal", "aalto", 0, aCount - 1, 0, 1); l ("pan", "panorointi", -1, 1, 0);
            l ("maa", "määrä", 0, 1, i ? 0.4 : 0.8); l ("kes", "kesto", 0, 1, 0.5); l ("ros", "rosoisuus", 0, 1, 0);
            l ("maab", "määrä B", 0, 1, i ? 0.4 : 0.8); l ("kesb", "kesto B", 0, 1, 0.5); l ("rosb", "rosoisuus B", 0, 1, 0);
        }
        auto l = [&] (const char* id, const char* n, double a, double b, double d, int laji = 0) { m.push_back ({ id, n, a, b, d, laji }); };
        l ("kir", "Kirkkaus", 0, 1, 0.5); l ("isku", "Isku", 0, 1, 0); l ("met", "Metalli", 0, 1, 0); l ("ela", "Elävyys", 0, 1, 0.2); l ("kos", "Kosketus", 0, 1, 0.5); l ("ase", "Asetelma A–B", 0, 1, 0);
        l ("vuo", "Liike", 0, 1, 0); l ("vuon", "Liikkeen nopeus", 0, 1, 0.3); l ("vuot", "Liikkeen tahti", 0, kJaksoja - 1, 0, 1); l ("parvi", "Parvi", 0, 1, 0); l ("alku", "Alku", 0, 1, 0); l ("paa", "Päästö", 0, 1, 0.4); l ("liu", "Liuku", 0, 1, 0);
        l ("mono", "Mono", 0, 1, 0, 2); l ("moodi", "Moodi", 0, 1, 0, 1); l ("kul", "Kuluma", 0, 1, 0.35); l ("bee", "Asetelma B käytössä", 0, 1, 0, 2); l ("taso", "Taso", 0, 1, 0.5); l ("lii", "Liikkeen laji", 0, lCount - 1, 0, 1);
        l ("meri", "Vetovoima", 0, 1, 0);
        l ("pinta", "Pintajännitys", 0, 1, 0);
        return m;
    }();
    return v;
}
inline Arvot oletukset() { Arvot a; for (auto& m : maaritykset()) a[m.id] = m.def; return a; }

// Parametrit moottorille. hae(i) = maaritykset()[i]:n arvo; pyora 0..1.
template <class F> void lueParam (F hae, double pyora, Param& q, double* morf = nullptr)
{
    static const std::map<std::string, size_t> hak = [] { std::map<std::string, size_t> h; for (size_t i = 0; i < maaritykset().size(); ++i) h[maaritykset()[i].id] = i; return h; }();
    static const size_t g = hak.at ("kir"); constexpr size_t kPer = 12; auto v = [&] (size_t i) { return (double) hae (i); };      // järjestys sama kuin yllä
    const bool b = v (g + 16) > 0.5; const double m0 = v (g + 5), m = b ? m0 + pyora * (1 - m0) : 0; if (morf) *morf = m;
    for (size_t i = 0; i < kPalloja; ++i)
    {
        const size_t o = i * kPer; auto& p = q.p[i]; auto s = [&] (size_t k) { return v (o + k); }; auto mix = [&] (size_t k) { return s (k) + m * (s (k + 3) - s (k)); };
        p.on = s (0) > 0.5; p.emo = (int) std::lround (s (1)) - 1; p.suhde = suhteet()[(size_t) std::clamp ((int) std::lround (s (2)), 0, (int) suhteet().size() - 1)] * std::pow (2.0, s (3) / 1200.0);
        p.aalto = (int) std::lround (s (4)); p.pan = s (5); p.a = { mix (6), mix (7), mix (8) };
    }
    q.kirkkaus = v (g); q.isku = v (g + 1); q.metalli = v (g + 2); q.elavyys = v (g + 3); q.kosketus = v (g + 4); q.vuovesi = v (g + 6); q.vuoHz = vuoHz (v (g + 7)); q.vuoJakso = jakso ((int) std::lround (v (g + 8)));
    q.parvi = v (g + 9); q.alku = v (g + 10); q.paasto = v (g + 11); q.liuku = v (g + 12); q.mono = v (g + 13) > 0.5; q.vanha = v (g + 14) > 0.5; q.kuluma = v (g + 15); q.taso = v (g + 17); q.liike = (int) std::lround (v (g + 18)); q.lisays = b ? 0 : pyora;
    q.meri = v (g + 19); q.pinta = v (g + 20);
}
inline Param param (const Arvot& a, double pyora = 0) { Param q; const auto& m = maaritykset(); lueParam ([&] (size_t i) { auto k = a.find (m[i].id); return k == a.end() ? m[i].def : k->second; }, pyora, q); return q; }

inline int suhdeIndeksi (double s) { int k = 0; for (size_t i = 0; i < suhteet().size(); ++i) if (std::abs (suhteet()[i] - s) < std::abs (suhteet()[(size_t) k] - s)) k = (int) i; return k; }
// Pallot tekstinä: "kohde,suhde,aalto,määrä,kesto[,rosoisuus[,pan[,hieno]]]" välilyönnein; kohde - = vesi, 1..6 = pallo.
inline void luePallot (Arvot& a, const std::string& t)
{
    std::istringstream s (t); std::string w; int i = 0;
    for (; i < kPalloja && s >> w; ++i)
    {
        std::istringstream x (w); std::string k; std::vector<std::string> o; while (std::getline (x, k, ',')) o.push_back (k); auto n = [&] (size_t j, double d) { return j < o.size() ? std::atof (o[j].c_str()) : d; };
        a[pid (i, "on")] = 1; a[pid (i, "emo")] = o[0] == "-" ? 0 : std::atof (o[0].c_str()); a[pid (i, "suh")] = suhdeIndeksi (n (1, 1)); a[pid (i, "aal")] = n (2, 0); a[pid (i, "maa")] = n (3, .5); a[pid (i, "kes")] = n (4, .5); a[pid (i, "ros")] = n (5, 0); a[pid (i, "pan")] = n (6, 0); a[pid (i, "hie")] = n (7, 0);
    }
    for (; i < kPalloja; ++i) { a[pid (i, "on")] = 0; a[pid (i, "emo")] = 1; }
}
inline void peiliB (Arvot& a) { for (int i = 0; i < kPalloja; ++i) for (auto k : { "maa", "kes", "ros" }) a[pid (i, (std::string (k) + "b").c_str())] = a[pid (i, k)]; }
// Toinen asetelma: "määrä,kesto[,rosoisuus]" palloittain, tyhjä = ei käytössä
inline void lueB (Arvot& a, const std::string& t)
{
    peiliB (a); a["bee"] = t.empty() ? 0 : 1; std::istringstream s (t); std::string w;
    for (int i = 0; i < kPalloja && s >> w; ++i) { std::istringstream x (w); std::string k; int j = 0; while (std::getline (x, k, ',') && j < 3) { static const char* n[3] = { "maab", "kesb", "rosb" }; a[pid (i, n[j++])] = std::atof (k.c_str()); } }
}
inline void lueTeksti (Arvot& a, const std::string& t) { std::istringstream s (t); std::string w; while (s >> w) { const auto e = w.find ('='); if (e != std::string::npos) a[w.substr (0, e)] = std::atof (w.c_str() + e + 1); } }

// Arvonta. laji 0 = mikä vain, 1 = basso, 2 = lyöty (kello, piano), 3 = padi, 4 = lead
inline void arvo (Arvot& a, uint32_t siemen, int laji = 0)
{
    std::mt19937 r (siemen); auto u = [&] (double lo, double hi) { return lo + (hi - lo) * std::generate_canonical<double, 32> (r); }; auto on = [&] (double p) { return u (0, 1) < p; };
    auto valitse = [&] (std::initializer_list<double> l) { return *(l.begin() + std::min ((size_t) (u (0, 1) * (double) l.size()), l.size() - 1)); };
    const bool moodi = a["moodi"] > 0.5; const double kul = a["kul"], taso = a["taso"]; a = oletukset(); a["moodi"] = moodi; a["kul"] = kul; (void) taso; if (laji == 0) laji = 1 + (int) u (0, 3.999);
    const int n = laji == 1 ? 2 + (int) u (0, 2.99) : 3 + (int) u (0, 3.99); const bool pito = laji == 3 || laji == 4; std::string t;
    for (int i = 0; i < n; ++i)
    {
        const bool vesi = i == 0 || (i == 2 && laji != 1 && on (0.75)) || (i == 4 && on (0.5)); const int e = vesi ? -1 : i == 3 || i == 5 ? i - 1 : (int) u (0, i - 0.001);
        const double s = vesi ? (laji == 1 ? valitse ({ .5, .5, 1 }) : i == 0 ? 1 : valitse ({ 1, 1, 2, 2, .5, 3 })) : laji == 1 ? valitse ({ .5, 1, 1, 2, 2, 3 }) : laji == 2 ? valitse ({ 1, 1, 2, 3.5, 4, 5.4, 7, 11, 14, 1.41 }) : valitse ({ 1, 1, 1, 2, 2, 3, 4, 5 });
        const double kes = pito ? (vesi ? u (.67, laji == 3 ? .85 : .7) : on (.75) ? u (.66, laji == 3 ? .92 : .74) : u (.25, .5)) : vesi ? u (laji == 1 ? .4 : .38, laji == 1 ? .62 : .54) : u (.12, .48);
        const double maa = vesi ? (i ? u (.45, .8) : .85) : u (.2, laji == 1 ? .55 : .5) * (s > 6 ? .8 : 1); const int w = on (.72) ? 0 : (int) u (1, 6.99);
        std::ostringstream o; o << (vesi ? std::string ("-") : std::to_string (e + 1)) << ',' << s << ',' << w << ',' << maa << ',' << kes << ',' << (on (.3) ? u (.15, laji == 1 ? .6 : .45) : 0) << ',' << (vesi && i ? u (-.5, .5) : 0) << ' '; t += o.str();
    }
    luePallot (a, t); peiliB (a); a["isku"] = pito ? 0 : u (0, .4); a["kos"] = u (.3, .8); a["ela"] = u (.1, .5); a["parvi"] = laji == 3 ? u (.3, .7) : on (.35) ? u (.15, .5) : 0; a["paa"] = laji == 3 ? u (.6, .8) : u (.3, .55); a["mono"] = laji == 1 || (laji == 4 && on (.5)); a["liu"] = laji == 4 || laji == 1 ? (on (.4) ? u (.1, .4) : 0) : 0;
    if (laji == 3 || on (.45)) { a["lii"] = laji == 2 ? valitse ({ lJousi, lJousi, lKiertorata, lBiljardi }) : (double) (int) u (0, lCount - .001); a["vuo"] = u (.15, .6); if (on (.5)) a["vuot"] = 1 + (int) u (0, laji == 3 ? 4.99 : 8.99); else a["vuon"] = u (.1, .5); } if (laji == 2 && on (.25)) a["met"] = u (.1, .7);
    // toinen asetelma: samat pallot, eri paikat
    a["bee"] = 1; for (int i = 0; i < n; ++i) { const bool v = a[pid (i, "emo")] < .5; a[pid (i, "maab")] = std::clamp (a[pid (i, "maa")] + (v ? u (-.3, .1) : u (-.2, .35)), 0.05, 1.0); a[pid (i, "kesb")] = std::clamp (a[pid (i, "kes")] + u (-.08, .12), 0.1, 0.95); if (on (.4)) a[pid (i, "rosb")] = u (0, .6); }
}
inline void muunnelma (Arvot& a, uint32_t siemen)
{
    std::mt19937 r (siemen); auto u = [&] (double lo, double hi) { return lo + (hi - lo) * std::generate_canonical<double, 32> (r); };
    for (int i = 0; i < kPalloja; ++i) { const bool v = a[pid (i, "emo")] < .5; for (auto k : { "maa", "maab" }) a[pid (i, k)] = std::clamp (a[pid (i, k)] + u (-.13, .13), 0.05, 1.0); for (auto k : { "kes", "kesb" }) a[pid (i, k)] = std::clamp (a[pid (i, k)] + u (-.07, .07), 0.05, 1.0); if (! v && u (0, 1) < .25) a[pid (i, "suh")] = std::clamp (a[pid (i, "suh")] + std::round (u (-2, 2)), 0.0, (double) suhteet().size() - 1); if (u (0, 1) < .15) a[pid (i, "aal")] = std::floor (u (0, 6.99)); }
    for (auto k : { "isku", "met", "ela", "parvi", "vuo" }) if (a[k] > 0.01) a[k] = std::clamp (a[k] + u (-.12, .12), 0.0, 1.0);
}
} // namespace pm
