# Pallomeri

FM-syntikka, jossa algoritmi on maisema. VST3 ja itsenäinen ohjelma, Windows. Moottorissa on enintään kuusi palloa (operaattoria): vedessä kelluva pallo kuuluu, ilmassa leijuva muokkaa sitä palloa, johon se on kiinnitetty.

## Pallot

| Mitä näet | Mitä se on |
|---|---|
| Etäisyys emosta | FM:n määrä: lähempänä voimakkaampi, lanka paksumpi |
| Vasen – oikea | Kesto: vasemmalla napsahdus, keskellä pitkä hiipuma, oikealla pito ja yhä hitaampi nousu |
| Syvyys vedessä | Taso: pinnalla kovimmillaan |
| Väri | Taajuussuhde: oktaavit ovat samaa väriä |
| Koko | Taajuussuhde: matala on iso |
| Käyrä pallon sisällä | Pallon oma aaltomuoto muokkauksen jälkeen |
| Meren pinta | Syntikan ulostulo |
| Vuorokaudenaika | Kirkkaus-makro |
| Revontulet | Efektit, erityisesti viive ja kaiku |

Hiiri: vedä palloa (**Vaihto** = vain etäisyys, **Alt** tai **Ctrl** = vain kesto), rulla vaihtaa suhteen, **Ctrl + rulla** rosoisuuden, kaksoisklikkaus lisää pallon, oikea nappi avaa valikon.

## Moodit

- **Hifi**: 4× ylinäytteistys, liukuvat verhot, puhdas sini.
- **Vanha**: moottori pyörii omalla kiinteällä taajuudellaan (49,7–11 kHz), vaihe ja verho ovat portaittaisia ja muuntimessa on nollakohdan porras kuten 80–90-luvun FM-piireissä. **Kuluma** säätää rosoisuutta. Mallina yleiset piirteet, ei mikään tietty piiri.

## Liike

Pallojen liike on osa soundia. Ilmiöt: Vuorovesi, Jousi, Heiluri, Kiertorata, Aallokko ja Biljardi. Säännöt, joilla se pysyy musikaalisena (`Source/Liike.h`):

1. Liike ei koskaan muuta säveltasoa, vain sointia, tasoa ja paikkaa.
2. Liike on rajattu ja pysyy kotipaikan ympärillä.
3. Nopeuden voi lukita isännän tahtiin, ja pallojen omat nopeudet ovat sen yksinkertaisia suhteita.

## Asetelmat A ja B

Samoilla palloilla voi olla kahdet paikat. Modulaatiopyörä liu'uttaa ne A:sta B:hen. Jos B ei ole käytössä, pyörä ja jälkikosketus vetävät kaikkia ilmassa olevia palloja lähemmäs.

## Rakentaminen

```sh
git submodule update --init
cmake -B build -A x64
cmake --build build --config Release --target Pallomeri_VST3 Pallomeri_Standalone
```

Testit: `tests/MoottoriTest.cpp` (moottori, ei JUCEa) ja `PluginTest` (`-DPM_BUILD_TESTS=ON`). Efektit ja turvaketju tulevat [kirjastosta](https://github.com/s2000591/kirjasto). Uusi julkaisu syntyy, kun `CMakeLists.txt`:n versio nousee mainissa.

Fontit: Fraunces, Figtree ja VT323 (SIL OFL 1.1, lisenssit kansiossa `Resources`).

## Kevennys ja uudet efektit 0.3.0

Muut aallot kuin sini lasketaan lohkoina, kun pallolla ei ole rosoisuutta. "Viululautta" keveni noin 44 → 18 % ja "Tyrskyt" 29 → 8 % yhdestä ytimestä (pilvikone). Ääni on ennallaan: 338 koetta on bitilleen samoja.

Efektimoduulissa on viisi uutta valintaa listojen lopussa: **Kompressori** (väri), **Pumppu** ja **Binauraali** (liike), **Pakkaus** ja **Kielipari** (outo). Vanhat presetit ja projektit toimivat. Jos olet piirtänyt DAWiin automaatiota **efektin valinnalle**, tarkista se, koska listat pitenivät. Ei kokeiltu DAWissa.

## Elävä meri 0.2.0

Kokeile Aamu-ohjelmalla. Pidä sointua pohjassa, valitse Aallokko ja nosta Liike 60 prosenttiin.

- **Veto** (meri) käynnistää massan, jousen ja kosketusvoimien laskennan. Suuret pallot liikkuvat raskaammin. Biljardissa osumat lasketaan tällöin maiseman säteistä vanhan erillisen pöydän sijaan. Pieniä päällekkäisyyksiä sallitaan.
- **Pinta** (pinta) laskee kaikki ilmassa olevat pallot veteen. Kun pallo leikkaa pinnan, sen suora ääni voimistuu ja sen emolle syötetty vaihemodulaatio vähenee. Nosta hitaasti nollasta täyteen ja takaisin. Liike ja pallon kotipaikka vaikuttavat siihen, missä vaiheessa se tavoittaa pinnan.
- Kummankin oletus on 0. Säätimet ovat yhteisiä kaikille äänille, ja ne voi automatisoida. Hiirellä vedettäessä muokataan edelleen alkuperäistä kotipaikkaa ja kytkentää.

Itsenäinen testi ja kuivat stereoääniesimerkit voi ajaa projektin juuressa (C++17).

```sh
c++ -O2 -std=c++17 -ISource tests/MeriTest.cpp -o MeriTest
./MeriTest
c++ -O2 -std=c++17 -ISource tests/MeriDemo.cpp -o MeriDemo
./MeriDemo
ffplay -f f32le -ar 48000 -ac 2 meri0.raw
```

Demon tiedostot ovat meri0.raw (Pintajännitys), meri1.raw (Lasipallot) ja meri2.raw (Yömeri).
