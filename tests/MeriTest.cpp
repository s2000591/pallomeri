#include "Presetit.h"
#include <cstdio>
#include <cstdlib>
using namespace pm;
static void check (bool ok, const char* text)
{
    std::printf ("%s %s\n", ok ? "OK" : "FAIL", text);
    if (!ok) std::exit (1);
}
int main()
{
    auto a = oletukset();
    luePallot (a, "-,1,0,.8,.7 1,2,0,.65,.7");
    Param p = param (a);
    Moottori m;
    float L[4800], R[4800];
    int notes[12];
    auto play = [&] { m.process (L, R, 4800); };
    auto start = [&] { m.prepare (48000); m.set (p); m.noteOn (60, 1); play(); };
    p.mono = true;
    start(); m.pedaali (true); m.noteOff (60); m.noteOn (64, 1); m.pedaali (false);
    check (m.nuotit (notes, 12) == 1 && notes[0] == 64, "mono + pedaali");
    p.mono = false;
    start(); m.noteOn (60, 1); m.noteOff (60);
    check (m.nuotit (notes, 12) == 1, "päällekkäiset nuotit");
    m.noteOff (60); check (m.nuotit (notes, 12) == 0, "toinen vapautus");
    m.pedaali (true); start(); m.noteOff (60);
    check (m.nuotit (notes, 12) == 0, "pedaalin nollaus");
    start(); auto silent = p; silent.p[0].a.maa = 0; m.set (silent);
    for (int i = 0; i < 10; ++i) play();
    m.set (p); play();
    check (m.soivia() == 1 && *std::max_element (L, L+4800) > .01, "paluu hiljaisesta asetelmasta");
    a["pinta"] = 1; a["meri"] = .9;
    p = param (a);
    check (p.pinta == 1 && p.meri == .9, "parametrien luku");
    for (bool vintage : {false,true})
    {
        p.vanha = vintage; p.vuovesi = .85;
        for (int mode = 0; mode < lCount; ++mode)
        {
            p.liike = mode;
            start();
            for (int j = 0; j <= 10; ++j)
            {
                p.pinta = .1*j;
                m.set (p); play();
                for (int i = 0; i < 4800; ++i)
                    if (!std::isfinite (L[i]+R[i]) || std::abs (L[i])+std::abs (R[i]) > 3) return 2;
                const auto& b = m.maisema().k[1];
                if ((j==0 && b.syvyys > .00001) || (j==10 && b.syvyys < .99999)) return 3;
            }
        }
        check (true, vintage ? "Vanha, kuusi liikettä" : "Hifi, kuusi liikettä");
    }
    ElavaMeri scene;
    scene.koti (0,-1,p.p[0]); scene.koti (1,-1,p.p[0]);
    scene.k[1].x += 45; scene.k[1].vx = -120;
    scene.aja (.001,1,0,0,Liike{});
    check (scene.k[0].osuma > 0 && scene.k[1].osuma > 0, "osuma näkyvässä tilassa");
    // Eristä veden alle laskeutuvan modulaattorin suora lähtö.
    p = param (a); p.p[0].a.maa = 0; p.pinta = 0; p.meri = 0;
    start();
    check (*std::max_element (L,L+4800) == 0, "ilmassa vain FM");
    p.pinta = 1; m.set (p); play();
    check (*std::max_element (L,L+4800) > .01, "vedessä oma ääni");
}
