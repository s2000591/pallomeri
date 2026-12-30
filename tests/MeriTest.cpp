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
}
