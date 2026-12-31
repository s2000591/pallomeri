#include "PluginEditor.h"
using namespace juce; using namespace pm::ui;

PallomeriEditor::PallomeriEditor (PallomeriProcessor& p) : AudioProcessorEditor (p), proc (p), meri (p), efektit (p.apvts), koskettimet (p.nappaimet, MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&look); addAndMakeVisible (sisus); auto nay = [this] (Component& c) { sisus.addAndMakeVisible (c); };
    nay (meri); meri.setTooltip (u8 ("Vedä palloa: lähempänä emoa vahvempi muokkaus, vasemmalla lyhyt ja oikealla pitkä. Vedessä pallo kuuluu, syvemmällä hiljempaa. Vaihto = vain etäisyys, Alt = vain kesto. Rulla vaihtaa suhteen, Ctrl + rulla rosoisuuden. Kaksoisklikkaus lisää pallon, oikea nappi avaa valikon.")); meri.valitse = [this] (int i) { valitsePallo (i); };
    logo.setText ("Pallomeri", dontSendNotification); logo.setColour (Label::textColourId, kTeksti); nay (logo); versio.setText ("v" PM_VERSION, dontSendNotification); nay (versio);
    for (int i = 0; i < proc.getNumPrograms(); ++i) { if (i == 0) preset.addSectionHeading ("Hifi"); if (i == 20) preset.addSectionHeading ("Vanha"); if (i == 26) preset.addSectionHeading ("Liike"); preset.addItem (proc.getProgramName (i), i + 1); }
    preset.onChange = [this] { const int i = preset.getSelectedId() - 1; if (i >= 0) { proc.talletaPalautus(); proc.setCurrentProgram (i); } }; preset.setTooltip ("Presetit"); nay (preset);
    auto nappi = [&] (TextButton& n, const char* t, const char* ohje, std::function<void()> f) { n.setButtonText (u8 (t)); n.setTooltip (u8 (ohje)); n.onClick = std::move (f); nay (n); };
    auto siirry = [this] (int d) { const int n = proc.getNumPrograms(); proc.talletaPalautus(); proc.setCurrentProgram ((proc.getCurrentProgram() + d + n) % n); };
    nappi (ed, "<", "Edellinen preset", [siirry] { siirry (-1); }); nappi (se, ">", "Seuraava preset", [siirry] { siirry (1); });
    { int k = 1; for (auto t : { "Mikä vain", "Basso", "Lyöty", "Padi", "Lead" }) laji.addItem (u8 (t), k++); } laji.setSelectedId (1, dontSendNotification); laji.setTooltip (u8 ("Mitä ARVO arpoo")); nay (laji);
    nappi (arpa, "ARVO", "Uusi soundi: pallot, asetelmat, liike ja efektit", [this] { proc.arvo (laji.getSelectedId() - 1); }); nappi (muunna, "MUUNNA", "Pieni muunnelma nykyisestä soundista", [this] { proc.muunna(); }); nappi (palaa, "PALAA", "Peru viimeisin muutos (40 askelta)", [this] { proc.palauta(); });
    nappi (hifi, "HIFI", "Puhdas moottori: 4× ylinäytteistys ja liukuvat verhot", [this] { proc.set ("moodi", 0); }); nappi (vanha, "VANHA", "80-luvun FM-piirin rosoisuus: kiinteä matala näytetaajuus, porrastettu verho ja karkea muunnin", [this] { proc.set ("moodi", 1); });
    nappi (sivuMeri, "MERI", "Pallot ja soundi", [this] { sivu (0); }); nappi (sivuFx, "EFEKTIT", "Viisi efektipaikkaa", [this] { sivu (1); });

    auto ryhma = [&] (GroupComponent& g, const char* t) { g.setText (u8 (t)); nay (g); g.toBehind (&logo); }; ryhma (gPallo, "Pallo"); ryhma (gMakro, "Makrot"); ryhma (gLiike, "Liike ja asetelmat"); ryhma (gSoitto, "Soitto");
    nay (suhde.b); suhde.b.setTooltip (u8 ("Taajuussuhde soitettuun säveleen. Sama väri = sama sävel eri oktaavissa.")); nay (aalto.b); aalto.b.setTooltip ("Pallon oma aaltomuoto ennen muokkausta"); nay (kohde.b); kohde.b.setTooltip (u8 ("Mihin pallo on kiinni: vedessä se kuuluu, toisessa pallossa se muokkaa sitä"));
    nappi (lisaa, "+ Pallo", "Lisää pallo valittuun (enintään kuusi)", [this] { const int n = proc.lisaaPallo (meri.valittu); if (n >= 0) valitsePallo (n); }); nappi (poista, "Poista", "Poistaa valitun pallon. Siihen kiinnitetyt siirtyvät sen paikalle.", [this] { proc.poistaPallo (meri.valittu); });
    nuppi ("maa", "Määrä", "Etäisyys: ilmassa muokkauksen voimakkuus, vedessä taso"); nuppi ("kes", "Kesto", "Vasemmalla napsahdus, keskellä pitkä hiipuma, oikealla pito ja yhä hitaampi nousu"); nuppi ("ros", "Rosoisuus", "Pallo muokkaa itseään: sini kallistuu sahaksi ja lopulta kohinaksi"); nuppi ("hie", "Vire", "Vire sentteinä: pienikin ero saa soinnin huojumaan"); nuppi ("pan", "Paikka", "Panorointi (kuuluu vain vedessä)");
    struct T { const char *id, *nimi, *ohje; };
    for (const T& t : { T { "kir", "Kirkkaus", "Kaikki muokkaus voimakkaammaksi tai pehmeämmäksi. Maisemassa yöstä aamuun." }, T { "isku", "Isku", "Pallot tönäistään hetkeksi lähemmäs jokaisen nuotin alussa" }, T { "met", "Metalli", "Siirtää ilmassa olevat pallot irti tasasuhteista: kellomaisuus kasvaa" }, T { "ela", "Elävyys", "Pieniä eroja äänestä toiseen: vire, kesto ja hidas vaellus" }, T { "kos", "Kosketus", "Kuinka paljon soittovoima vaikuttaa kirkkauteen ja tasoon" }, T { "parvi", "Parvi", "Kaksi viritettyä parvea vasemmalle ja oikealle: leveys ja huojunta" },
                        T { "meri", "Veto", "Vetovoima ja osumat näkyvien pallojen välillä. Kokeile Biljardia ja Liikettä." },
                        T { "pinta", "Pinta", "Laskee modulaattorit veteen. FM vaihtuu jatkuvasti kuultavaksi ääneksi." },
                        T { "vuo", "Liike", "Kuinka paljon pallojen liike kuuluu. Liike muuttaa sointia, tasoa ja paikkaa, ei säveltasoa." }, T { "vuon", "Nopeus", "Liikkeen nopeus, kun tahti on Vapaa" }, T { "alku", "Alku", "Koko äänen pehmeä alku" }, T { "paa", "Päästö", "Kuinka pitkään ääni soi, kun kosketin nousee" }, T { "liu", "Liuku", "Liuku sävelestä toiseen" }, T { "taso", "Taso", "Äänenvoimakkuus" }, T { "kul", "Kuluma", "Kuinka vanha piiri on: 49 kHz:stä 11 kHz:iin ja bitit vähenevät (vain vanha moodi)" } })
        sido (nuppi (t.id, t.nimi, t.ohje), t.id);
    nay (liike.b); sido (liike, "lii"); nay (tahti.b); sido (tahti, "vuot"); tahti.b.setTooltip ("Liikkeen kierros isännän tahdissa");
    nappi (a, "A", "Asetelma A", [this] { proc.set ("ase", 0); }); nappi (b, "B", "Asetelma B: pallojen toiset paikat. Modulaatiopyörä liu'uttaa pallot A:sta B:hen. Ensimmäinen klikkaus kopioi A:n pohjaksi.", [this] { proc.lisaaB(); proc.set ("ase", 1); });
    morf.setSliderStyle (Slider::LinearHorizontal); morf.setTextBoxStyle (Slider::NoTextBox, true, 0, 0); morf.setTooltip (u8 ("Liu'uta asetelmien välillä")); nay (morf); morfA = std::make_unique<S::SliderAttachment> (proc.apvts, "ase", morf);
    mono.setClickingTogglesState (true); mono.setButtonText ("Mono"); mono.setTooltip (u8 ("Yksi ääni kerrallaan, sidotut sävelet liukuvat")); nay (mono); monoA = std::make_unique<S::ButtonAttachment> (proc.apvts, "mono", mono);
    nay (efektit); efektit.ennenMuutosta = [this] { proc.talletaPalautus(); }; efektit.setVisible (false);
    koskettimet.setColour (MidiKeyboardComponent::whiteNoteColourId, Colour (0xfff1e4dc)); koskettimet.setColour (MidiKeyboardComponent::blackNoteColourId, kTumma); koskettimet.setColour (MidiKeyboardComponent::keyDownOverlayColourId, kAurinko); koskettimet.setColour (MidiKeyboardComponent::mouseOverKeyOverlayColourId, kAurinko.withAlpha (0.3f)); koskettimet.setColour (MidiKeyboardComponent::keySeparatorLineColourId, kViiva); koskettimet.setColour (MidiKeyboardComponent::shadowColourId, Colours::transparentBlack); koskettimet.setAvailableRange (24, 96); koskettimet.setKeyWidth (1068.0f / 43.0f); koskettimet.setScrollButtonsVisible (false); nay (koskettimet);
    valitsePallo (0); sivu (0); paivita(); setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) W / H); setResizeLimits (770, 560, 2200, 1600); setSize (W, H); startTimerHz (30);
}
PallomeriEditor::~PallomeriEditor() { stopTimer(); setLookAndFeel (nullptr); }
PallomeriEditor::Nuppi& PallomeriEditor::nuppi (const String& k, const char* nimi, const char* ohje)
{
    auto& n = *(nupit[k] = std::make_unique<Nuppi>()); n.s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag); n.s.setTextBoxStyle (Slider::NoTextBox, true, 0, 0); n.s.setTooltip (u8 (ohje)); n.s.onDragStart = [this] { proc.talletaPalautus(); }; n.l.setText (u8 (nimi), dontSendNotification); n.l.setJustificationType (Justification::centred); n.l.setInterceptsMouseClicks (false, false); sisus.addAndMakeVisible (n.s); sisus.addAndMakeVisible (n.l); return n;
}
void PallomeriEditor::sido (Nuppi& n, const String& id) { if (n.id == id) return; n.a = nullptr; n.id = id; n.a = std::make_unique<S::SliderAttachment> (proc.apvts, id, n.s); if (auto* p = proc.apvts.getParameter (id)) n.s.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue())); }
void PallomeriEditor::sido (Valinta& v, const String& id) { if (v.id == id) return; v.a = nullptr; v.id = id; if (v.b.getNumItems() == 0) v.b.addItemList (proc.apvts.getParameter (id)->getAllValueStrings(), 1); v.a = std::make_unique<S::ComboBoxAttachment> (proc.apvts, id, v.b); }
void PallomeriEditor::valitsePallo (int i)
{
    i = jlimit (0, pm::kPalloja - 1, i); meri.valittu = i; muok = meri.muokattava(); auto id = [i] (const char* k) { return String (pm::pid (i, k)); }; const String ab = muok ? "b" : "";
    for (auto k : { "maa", "kes", "ros" }) sido (*nupit[k], id (k) + ab); for (auto k : { "hie", "pan" }) sido (*nupit[k], id (k)); sido (suhde, id ("suh")); sido (aalto, id ("aal")); sido (kohde, id ("emo")); gPallo.setText ("Pallo " + String (i + 1) + (proc.get ("bee") > 0.5 ? (muok ? ", asetelma B" : ", asetelma A") : ""));
}
void PallomeriEditor::paivita()
{
    if (muutos != proc.muutos) { muutos = proc.muutos; preset.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification); if (proc.get (pm::pid (meri.valittu, "on")) < 0.5) for (int i = 0; i < pm::kPalloja; ++i) if (proc.get (pm::pid (i, "on")) > 0.5) { meri.valittu = i; break; } valitsePallo (meri.valittu); }
    if (muok != meri.muokattava()) valitsePallo (meri.valittu);
    const bool v = proc.get ("moodi") > 0.5, bee = proc.get ("bee") > 0.5, vapaa = proc.get ("vuot") < 0.5; hifi.setToggleState (! v, dontSendNotification); vanha.setToggleState (v, dontSendNotification); a.setToggleState (bee && muok == 0, dontSendNotification); b.setToggleState (bee && muok == 1, dontSendNotification); morf.setEnabled (bee); morf.setAlpha (bee ? 1.0f : 0.35f); nupit["kul"]->s.setEnabled (v); nupit["kul"]->s.setAlpha (v ? 1.0f : 0.35f); nupit["vuon"]->s.setEnabled (vapaa); nupit["vuon"]->s.setAlpha (vapaa ? 1.0f : 0.35f); palaa.setEnabled (proc.voiPalauttaa()); liike.b.setTooltip (u8 (pm::liikeOhje ((int) proc.get ("lii"))));
    { const auto c = Colour::fromHSL (savy (pm::suhteet()[(size_t) proc.get (pm::pid (meri.valittu, "suh"))]), 0.75f, 0.68f, 1.0f); for (auto k : { "maa", "kes", "ros", "hie", "pan" }) if (nupit[k]->s.findColour (Slider::thumbColourId) != c || ! nupit[k]->s.isColourSpecified (Slider::thumbColourId)) nupit[k]->s.setColour (Slider::thumbColourId, c); int n = 0; for (int i = 0; i < pm::kPalloja; ++i) n += proc.get (pm::pid (i, "on")) > 0.5; lisaa.setEnabled (n < pm::kPalloja); poista.setEnabled (n > 1); }
    if (pikselit != v || pm::ui::pikselit() != v) { pikselit = v; pm::ui::pikselit() = v; resized(); sendLookAndFeelChange(); repaint(); }
}
void PallomeriEditor::sivu (int s)
{
    nytSivu = s; sivuMeri.setToggleState (s == 0, dontSendNotification); sivuFx.setToggleState (s == 1, dontSendNotification); meri.himmea = s == 1; efektit.setVisible (s == 1); for (auto* c : std::initializer_list<Component*> { &gPallo, &gMakro, &gLiike, &gSoitto, &suhde.b, &aalto.b, &kohde.b, &lisaa, &poista, &liike.b, &tahti.b, &a, &b, &morf, &mono }) c->setVisible (s == 0); for (auto& n : nupit) { n.second->s.setVisible (s == 0); n.second->l.setVisible (s == 0); } resized();
}
void PallomeriEditor::pane (const String& k, int x, int y, int w) { auto& n = *nupit[k]; n.s.setBounds (x + (74 - w) / 2, y, w, w); n.l.setFont (fontti (13.5f)); n.l.setBounds (x - 6, y + w - 3, 86, 18); }
void PallomeriEditor::resized()
{
    sisus.setBounds (0, 0, W, H); sisus.setTransform (AffineTransform::scale ((float) getWidth() / (float) W)); logo.setFont (otsikko (31)); logo.setBounds (12, 7, 142, 36); versio.setFont (fontti (13)); versio.setBounds (150, 19, 50, 20);
    ed.setBounds (204, 10, 28, 30); preset.setBounds (236, 10, 172, 30); se.setBounds (412, 10, 28, 30); laji.setBounds (456, 10, 108, 30); arpa.setBounds (568, 10, 62, 30); muunna.setBounds (634, 10, 78, 30); palaa.setBounds (716, 10, 68, 30); hifi.setBounds (804, 10, 56, 30); vanha.setBounds (862, 10, 66, 30); sivuMeri.setBounds (944, 10, 56, 30); sivuFx.setBounds (1002, 10, 86, 30);
    meri.setBounds (0, 50, W, nytSivu == 0 ? 428 : 662); const int y = 484, h = 226; gPallo.setBounds (12, y, 384, h); gMakro.setBounds (404, y, 236, h); gLiike.setBounds (648, y, 212, h); gSoitto.setBounds (868, y, 220, h);
    suhde.b.setBounds (24, y + 30, 100, 30); aalto.b.setBounds (130, y + 30, 128, 30); kohde.b.setBounds (264, y + 30, 120, 30); lisaa.setBounds (24, y + 70, 100, 30); poista.setBounds (130, y + 70, 80, 30); { int x = 20; for (auto k : { "maa", "kes", "ros", "hie", "pan" }) { pane (k, x, y + 122, 72); x += 74; } }
    { int i = 0; for (auto k : { "kir", "isku", "met", "ela", "kos", "parvi" }) { pane (k, 411 + (i % 3) * 74, y + 30 + (i / 3) * 96, 66); ++i; } } pane ("vuo", 656, y + 60, 38); pane ("vuon", 756, y + 60, 38);
    pane ("meri", 656, y + 114, 38); pane ("pinta", 756, y + 114, 38); liike.b.setBounds (658, y + 28, 106, 30); tahti.b.setBounds (768, y + 28, 84, 30); a.setBounds (658, y + 172, 34, 34); morf.setBounds (698, y + 172, 112, 34); b.setBounds (816, y + 172, 34, 34);
    { int i = 0; for (auto k : { "alku", "paa", "liu", "kul", "taso" }) { pane (k, 871 + (i % 3) * 71, y + 30 + (i / 3) * 96, 64); ++i; } } mono.setBounds (1018, y + 142, 58, 32); efektit.setBounds (14, 120, W - 28, 480); efektit.asetaFontti (fontti (14)); koskettimet.setBounds (16, 720, W - 32, 72);
}
