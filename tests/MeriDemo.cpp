// C++17. Kirjoittaa stereoääntä, 48 kHz, lomitettu float32.
#include "Presetit.h"
#include <fstream>
using namespace pm;
int main()
{
    for (int demo = 0; demo < 3; ++demo)
    {
        std::ofstream out (std::string ("meri") + std::to_string (demo) + ".raw", std::ios::binary);
        auto a = oletukset();
        luePallot (a, demo == 0 ? "-,1,0,.9,.72 1,3,0,.54,.73,0,-.55 1,2,0,.34,.78,0,.55" :
            demo == 1 ? "-,1,0,.86,.54 1,3.5,0,.46,.44,0,-.5 -,2,0,.55,.49,0,.4 3,7,0,.34,.39 1,2,0,.42,.49" :
            "-,.5,0,.8,.82,0,-.25 1,2,0,.45,.79,0,.3 -,1,0,.72,.84,0,.3 3,3,0,.36,.78,0,-.45 3,4,0,.25,.86,0,.6 1,1,0,.32,.72");
        auto p = param (a);
        p.paasto = demo == 1 ? .51 : .69;
        p.elavyys = .22; p.parvi = demo == 2 ? .46 : .13;
        p.liike = demo == 1 ? lBiljardi : lAallokko;
        p.vuoHz = demo == 1 ? .64 : .16;
        p.vuovesi = demo == 0 ? 0 : .76;
        p.meri = demo == 0 ? 0 : .84;
        p.isku = demo == 1 ? .12 : 0;
        Moottori m; m.prepare (48000);
        const int notes[] = {62,69,76,73,81,78,69,64,71,78,76,66,73,69,64,57};
        const int chords[][5] = {{38,57,61,64,68},{35,54,57,62,64},{31,50,57,61,66},{38,54,61,64,69}};
        for (int frame = 0; frame < (demo == 2 ? 28 : 16)*1000; ++frame)
        {
            const double t = frame * .001;
            p.pinta = demo == 0 ? .5-.5*std::cos (2*kPi*std::clamp ((t-2)/10.,0.,1.)) :
                demo == 1 ? (.82 * std::clamp ((t-5.8) * 5, 0., 1.)) : .59 + .38 * std::sin (t*.58);
            m.set (p);
            if (demo == 0)
            {
                if (!frame) m.noteOn (50,.86);
                if (frame == 13000) m.noteOff (50);
            }
            else if (demo == 1 && frame < 12000)
            {
                const int i = frame/375%16;
                if (frame%375 == 0) m.noteOn (notes[i], .62 + .09*(i%4));
                if (frame%375 == 240) m.noteOff (notes[i]);
            }
            else if (demo == 2 && frame < 24000)
            {
                for (int n : chords[frame/6000])
                {
                    if (frame%6000 == 0) m.noteOn (n,.72);
                    if (frame%6000 == 5700) m.noteOff (n);
                }
            }
            float l[48],r[48],st[96]; m.process (l,r,48);
            for (int i = 0; i < 48; ++i) { st[2*i]=l[i]; st[2*i+1]=r[i]; }
            out.write ((char*)st,sizeof st);
        }
        if (!out) return 1;
    }
}
