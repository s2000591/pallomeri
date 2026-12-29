#pragma once
// Tehdaspresetit. Järjestys on pysyvä: uudet lisätään loppuun. Muoto: ks. Oletukset.h (luePallot, lueB, lueTeksti) ja kirjaston Efektiketju.h.
#include "Oletukset.h"
namespace pm
{
struct Preset { const char *nimi, *pallot, *b, *arvot, *efektit; double taso; };
inline const std::vector<Preset>& presetit()
{
    static const std::vector<Preset> v = {
        { "Kello merellä",  "-,1,0,.85,.52 1,3.5,0,.43,.42 -,2,0,.5,.45,0,.4 3,7,0,.3,.3", "", "isku=.15 kos=.6 paa=.62 ela=.25 lii=1 vuo=.4 vuon=.75", "kaiku=sali:.3", .487 },
        { "Sähköpiano",     "-,1,0,.9,.49 1,1,0,.3,.44 -,1,0,.6,.46 3,14,0,.36,.24", "", "isku=.1 kos=.85 paa=.42 parvi=.12", "liike=juno:.35", .382 },
        { "Syväbasso",      "-,.5,0,.95,.55 1,.5,0,.42,.4,.25 2,2,0,.25,.28", ".95,.55 .6,.45,.5 .45,.35", "isku=.25 mono=1 liu=.12 paa=.3 ela=.1", "", .579 },
        { "Aamu",           "-,1,0,.8,.84 1,2,0,.36,.76 -,1,0,.6,.72,0,.3 3,1,0,.4,.66,.15 4,3,0,.25,.6", ".8,.84 .5,.8 .6,.72 .62,.7,.3 .45,.64", "parvi=.5 paa=.75 lii=4 vuo=.45 vuon=.3 ela=.45", "kaiku=sali:.35", .464 },
        { "Lasimeri",       "-,1,0,.75,.8 1,4,0,.24,.74 -,2,0,.55,.68,0,-.4 3,7,0,.2,.6 -,3,6,.25,.9,0,.5", ".7,.8 .42,.6 .6,.72 .36,.66 .5,.84", "parvi=.35 paa=.78 lii=2 vuo=.55 vuon=.38 ela=.5", "liike=ensemble:.3 kaiku=sali:.4", .454 },
        { "Urkuluoto",      "-,.5,0,.8,.645 -,1,0,.8,.665 -,1.5,0,.4,.655 -,2,0,.5,.68 -,4,0,.2,.69 4,3,0,.3,.2", ".8,.645 .8,.665 .7,.655 .75,.68 .6,.69 .3,.2", "kos=.15 paa=.2 ela=.15 parvi=.15", "liike=juno:.5:.9 kaiku=levy:.25", .409 },
        { "Vaskipilvi",     "-,1,0,.8,.68 1,1,0,.46,.67,.35 -,1,0,.6,.74,0,.2 3,1,0,.4,.7,.2", ".8,.68 .62,.67,.45 .6,.74 .6,.7,.35", "kos=.7 paa=.45 parvi=.4 ela=.35", "kaiku=levy:.25", .460 },
        { "Putkikellot",    "-,1,0,.75,.56 1,1.41,0,.5,.5 -,2,0,.5,.52 3,2.76,0,.4,.44 -,.5,0,.4,.6", "", "met=.25 paa=.7 kos=.5 ela=.2", "kaiku=sali:.4", .467 },
        { "Puupalikat",     "-,1,0,.95,.32 1,4,0,.35,.16 -,4,0,.45,.22", "", "isku=.35 kos=.75 paa=.35", "kaiku=levy:.18", .510 },
        { "Peukalopiano",   "-,1,0,.9,.4 1,5.4,0,.3,.24 1,3,0,.24,.3 -,6,0,.25,.18", "", "isku=.2 kos=.7 paa=.45 ela=.3", "viive=kasetti:.2 kaiku=levy:.2", .460 },
        { "Rantabasso",     "-,1,0,.9,.5 1,1,0,.45,.36,.3 1,3,0,.3,.18 -,.5,0,.7,.5", ".9,.5 .65,.42,.5 .5,.25 .7,.5", "isku=.5 kos=.8 mono=1 paa=.25", "", .621 },
        { "Vesilinko",      "-,.5,0,.95,.67 1,1,0,.55,.67,.3 2,1,0,.4,.67", ".95,.67 .8,.67,.5 .6,.67", "vuo=.85 vuot=8 mono=1 liu=.15 paa=.25 isku=.2", "viive=kasetti:.18", .604 },
        { "Pohjavirta",     "-,.5,0,.8,.84 1,1.5,0,.4,.7 2,.25,0,.35,.8 -,1,0,.5,.95,0,-.4 4,3,0,.3,.75 -,.25,0,.6,.74", ".8,.84 .62,.8 .6,.72 .6,.9 .55,.66 .6,.78", "vuo=.7 vuon=.1 parvi=.6 paa=.9 ela=.8", "outo=raepilvi:.25 kaiku=sali:.45", .573 },
        { "Pärske",         "-,1,0,.9,.36 1,2,0,.5,.25 2,7,0,.35,.14 -,2,0,.5,.3,0,.4", ".9,.42 .7,.35 .55,.22 .6,.38", "isku=.4 kos=.6 paa=.4 parvi=.25", "viive=perus:.3 kaiku=levy:.2", .441 },
        { "Tuulihuilu",     "-,1,0,.85,.67 1,1,7,.13,.7 -,2,0,.3,.68 -,4,7,.18,.3", ".85,.67 .3,.7 .5,.68 .3,.35", "kos=.5 paa=.38 ela=.6 vuo=.12 vuon=.88", "kaiku=sali:.3", .441 },
        { "Viululautta",    "-,1,5,.75,.72 1,1,0,.15,.68 -,1,5,.6,.78,0,.4,7 -,2,5,.4,.84,0,-.4,-6", ".75,.72 .4,.68 .6,.78 .6,.84", "parvi=.6 paa=.6 ela=.5 kir=.45", "liike=ensemble:.6 kaiku=sali:.3", .474 },
        { "Revontuli",      "-,1,0,.7,.76 1,3,0,.35,.66 2,1,0,.4,.72 -,2,2,.4,.86,0,.5 4,5,0,.28,.8 -,3,0,.2,.95,0,-.5", ".6,.76 .6,.72 .6,.66 .6,.88 .5,.7 .5,.92", "lii=3 vuo=.65 vuot=4 parvi=.5 paa=.85 ela=.7", "outo=raepilvi:.35 viive=kasetti:.2 kaiku=sali:.4", .489 },
        { "Metallisade",    "-,1,0,.7,.45 1,2.76,0,.5,.38 2,5.4,0,.35,.3 -,3.5,0,.4,.4,0,.5 4,11,0,.3,.25", "", "met=.8 isku=.2 parvi=.3 paa=.6 ela=.6 lii=5 vuo=.8 vuon=.55", "viive=perus:.25 kaiku=levy:.35", .698 },
        { "Kattilarumpu",   "-,.5,0,.95,.36 1,.5,0,.55,.14 -,1.41,7,.3,.13 1,1.41,0,.3,.28", "", "isku=.8 kos=.7 paa=.5", "kaiku=levy:.15", .472 },
        { "Tyrskyt",        "-,1,7,.7,.74 1,.25,7,.7,.7 -,16,7,.35,.92,0,.5 -,8,7,.5,.83,0,-.5", ".5,.76 .9,.7 .7,.9 .7,.82", "lii=4 vuo=.9 vuon=.24 parvi=.7 paa=.9 ela=.9", "kaiku=meri:.4", .739 },
        // vanha moodi
        { "Pelihalli",      "-,1,0,.9,.67 1,2,0,.42,.66,.2 -,2,1,.4,.67", ".9,.67 .65,.66,.5 .6,.67", "moodi=1 kul=.4 mono=1 liu=.2 paa=.25 vuo=.1 vuon=.9", "viive=perus:.25", .522 },
        { "Pikselibasso",   "-,.5,0,.95,.56 1,.5,0,.5,.46,.55 1,1,0,.3,.3", ".95,.56 .7,.5,.7 .5,.4", "moodi=1 kul=.55 mono=1 isku=.3 paa=.2", "", .574 },
        { "Äänikortti",     "-,1,1,.9,.47 1,1,0,.35,.4,.3 -,2,0,.35,.4 3,4,1,.25,.3", "", "moodi=1 kul=.5 kos=.6 paa=.35", "", .468 },
        { "Ruostekello",    "-,1,0,.85,.52 1,3.5,0,.5,.44 -,2.76,0,.4,.42 3,7,0,.35,.3", "", "moodi=1 kul=.75 met=.2 paa=.6 ela=.2", "kaiku=levy:.25", .443 },
        { "Loppuvastus",    "-,.5,0,.9,.67 1,.5,0,.6,.66,.7 2,1.41,0,.35,.5 -,1,4,.4,.72", ".9,.67 .85,.66,.9 .6,.6 .6,.72", "moodi=1 kul=.6 mono=1 liu=.3 lii=1 vuo=.6 vuot=7 paa=.3", "viive=perus:.2", .618 },
        { "Alkuvalikko",    "-,1,0,.8,.72 1,2,0,.32,.68 -,1,2,.4,.8,0,.4 3,3,0,.25,.72", ".8,.72 .55,.7 .5,.8 .45,.7", "moodi=1 kul=.3 parvi=.45 paa=.65 vuo=.3 vuot=4 ela=.35", "liike=juno:.3 kaiku=sali:.3", .426 },
        { "Planeettaurut",  "-,1,0,.75,.65 1,1,0,.45,.67 -,2,0,.5,.71,0,.4 3,3,0,.42,.67 -,.5,0,.8,.68,0,-.4 5,4,0,.35,.64", ".75,.65 .65,.68,.3 .65,.71 .6,.66 .6,.68 .55,.64", "lii=3 vuo=.95 vuot=5 paa=.4 parvi=.3 ela=.2", "viive=kasetti:.18 kaiku=sali:.25", .448 },
        { "Biljardikello",  "-,1,0,.8,.68 1,3,0,.3,.6 -,2,0,.5,.72,0,.5 3,5,0,.3,.7 -,4,0,.25,.64,0,-.5 5,7,0,.28,.5", "", "lii=5 vuo=1 vuot=5 paa=.65 parvi=.2", "viive=perus:.25 kaiku=levy:.3", .565 },
        { "Lankaleikki",    "-,.5,0,.9,.67 1,1,0,.5,.67 2,1,0,.42,.67 3,2,0,.35,.67", ".9,.67 .65,.67,.3 .6,.67 .5,.67", "lii=2 vuo=.9 vuot=6 mono=1 liu=.15 paa=.3 kos=.4", "viive=kasetti:.2", .613 },
        { "Ponnahduslauta", "-,1,0,.9,.55 1,2,0,.4,.6 -,1,0,.6,.5,0,.4 3,3.5,0,.35,.55", ".9,.55 .6,.62,.3 .7,.55 .55,.6", "lii=1 vuo=1 vuot=7 kos=.7 paa=.5 parvi=.2", "viive=perus:.22 kaiku=levy:.2", .498 },
    };
    return v;
}
inline Arvot presetinArvot (const Preset& p) { auto a = oletukset(); luePallot (a, p.pallot); lueB (a, p.b); lueTeksti (a, p.arvot); a["taso"] = p.taso; return a; }
} // namespace pm
