#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace juce;
static String u8 (const std::string& s) { return String::fromUTF8 (s.c_str()); }

static StringArray lista (const String& id)
{
    StringArray a; const auto k = id.fromFirstOccurrenceOf ("_", false, false);
    if (k == "emo") { a.add ("Vesi"); for (int i = 1; i <= pm::kPalloja; ++i) a.add ("Pallo " + String (i)); }
    if (k == "suh") for (double s : pm::suhteet()) a.add (String (s).replaceCharacter ('.', ',') + u8 (" ×"));
    if (k == "aal") for (int i = 0; i < pm::aCount; ++i) a.add (u8 (pm::aaltoNimi (i)));
    if (id == "lii") for (int i = 0; i < pm::lCount; ++i) a.add (u8 (pm::liikeNimi (i)));
    if (id == "vuot") a = { "Vapaa", "8 tahtia", "4 tahtia", "2 tahtia", "1 tahti", "1/2", "1/4", "1/8.", "1/8", "1/16" };
    if (id == "moodi") a = { "Hifi", "Vanha" };
    return a;
}
static String kesto (float k) { if (k < 0.6f) { const double t = 0.015 * std::pow (600.0, k / 0.6); return t < 1 ? String (roundToInt (t * 1000)) + " ms" : String (t, 1) + " s"; } const double a = std::pow ((k - 0.6) / 0.4, 2.0) * 4; return k < 0.64f ? String ("pito") : "nousu " + (a < 1 ? String (roundToInt (a * 1000)) + " ms" : String (a, 1) + " s"); }
static AudioProcessorValueTreeState::ParameterLayout asettelu()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    for (auto& m : pm::maaritykset())
    {
        const String id = m.id; const ParameterID pid { id, 1 }; const auto n = u8 (m.nimi);
        if (m.laji == 2) l.add (std::make_unique<AudioParameterBool> (pid, n, m.def > 0.5));
        else if (m.laji == 1) l.add (std::make_unique<AudioParameterChoice> (pid, n, lista (id), (int) m.def));
        else l.add (std::make_unique<AudioParameterFloat> (pid, n, NormalisableRange<float> ((float) m.lo, (float) m.hi), (float) m.def, AudioParameterFloatAttributes().withStringFromValueFunction ([id] (float v, int) -> String
        {
            const auto k = id.fromFirstOccurrenceOf ("_", false, false); if (k.startsWith ("kes")) return kesto (v); if (k == "hie") return String (v, 1) + " c"; if (k == "pan") return std::abs (v) < 0.01f ? String ("0") : (v < 0 ? "V" : "O") + String (roundToInt (std::abs (v) * 100));
            if (id == "vuon") return String (pm::vuoHz (v), 2) + " Hz"; if (id == "kir") return String (roundToInt ((v - 0.5f) * 200)); return String (roundToInt (v * 100));
        })));
    }
    kh::ui::lisaaEfektit (l); return l;
}

PallomeriProcessor::PallomeriProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "PALLOMERI", asettelu())
{
    for (auto& m : pm::maaritykset()) raaka.push_back (apvts.getRawParameterValue (m.id)); setCurrentProgram (0); historia.clear();
}
void PallomeriProcessor::prepareToPlay (double fs, int) { paine = 0; pyora = 0; moottori.prepare (fs); fx.prepare (fs); turva.prepare (fs); }
pm::Param PallomeriProcessor::nykyinen (double* morf) const { pm::Param p; pm::lueParam ([this] (size_t i) { return raaka[i]->load(); }, (double) pyora.load(), p, morf); return p; }

void PallomeriProcessor::processBlock (AudioBuffer<float>& buf, MidiBuffer& midi)
{
    ScopedNoDenormals nd; const int n = buf.getNumSamples(); buf.clear(); if (n == 0) return;
    pm::Param p; auto lue = [&] { pm::lueParam ([this] (size_t i) { return raaka[i]->load(); }, (double) pyora.load(), p); p.lisays = jmin (1.0, p.lisays + paine); moottori.set (p); }; lue();
    double bpm = 120, ppq = 0; bool soi = false; if (auto* ph = getPlayHead()) if (auto q = ph->getPosition()) { bpm = q->getBpm().orFallback (120.0); if (auto x = q->getPpqPosition()) { ppq = *x; soi = q->getIsPlaying(); } }
    nappaimet.processNextMidiBuffer (midi, 0, n, true); auto* L = buf.getWritePointer (0); auto* R = buf.getWritePointer (1); int done = 0;
    auto aja = [&] (int asti) { while (done < asti) { const int k = jmin (asti - done, 256); moottori.process (L + done, R + done, k, bpm, soi, ppq + done * bpm / 60.0 / getSampleRate()); done += k; } };
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage(); aja (jlimit (0, n, meta.samplePosition));
        if (m.isNoteOn()) moottori.noteOn (m.getNoteNumber(), m.getFloatVelocity()); else if (m.isNoteOff()) moottori.noteOff (m.getNoteNumber());
        else if (m.isPitchWheel()) moottori.bend ((m.getPitchWheelValue() - 8192) / 8192.0 * 2.0); else if (m.isControllerOfType (1)) { pyora = (float) m.getControllerValue() / 127.0f; lue(); } else if (m.isChannelPressure()) { paine = m.getChannelPressureValue() / 127.0; lue(); }
        else if (m.isSustainPedalOn()) moottori.pedaali (true); else if (m.isSustainPedalOff()) moottori.pedaali (false); else if (m.isAllNotesOff() || m.isAllSoundOff()) moottori.kaikkiPois();
    }
    aja (n); int nn[8]; const int kpl = moottori.nuotit (nn, 8); fx.process (buf, nn, kpl, ppq, bpm); turva.process (L, R, n);
    float pk = 0; int w = aaltoP; for (int i = 0; i < n; ++i) { pk = jmax (pk, std::abs (L[i]), std::abs (R[i])); if (i % 2 == 0) { aalto[(size_t) w] = 0.5f * (L[i] + R[i]); w = (w + 1) % kNaytto; } } aaltoP = w; taso = jmax (pk, taso * std::pow (0.05f, (float) (n / getSampleRate()) / 0.35f));
    for (size_t i = 0; i < pm::kPalloja; ++i) { hehku[i] = (float) moottori.hehku ((int) i); liikeS[i] = (float) moottori.liikkeet().s[i]; liikeA[i] = (float) moottori.liikkeet().a[i]; const auto& k = moottori.maisema().k[i];
        meriX[i] = (float) k.X; meriY[i] = (float) k.Y;
        osuma[i] = (float) (p.meri > 0 ? k.osuma : moottori.liikkeet().osuma[i]); }
}

void PallomeriProcessor::set (const String& id, double v) { if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 ((float) v)); }
pm::Arvot PallomeriProcessor::arvot() const { pm::Arvot a; for (size_t i = 0; i < raaka.size(); ++i) a[pm::maaritykset()[i].id] = raaka[i]->load(); return a; }
void PallomeriProcessor::aseta (const pm::Arvot& a) { for (auto& x : a) set (x.first, x.second); ++muutos; }
static uint32_t arpaluku() { return (uint32_t) Random::getSystemRandom().nextInt (0x7ffffff) + 1; }
void PallomeriProcessor::arvo (int laji)
{
    talletaPalautus(); const auto s = arpaluku(); auto a = arvot(); pm::arvo (a, s, laji); aseta (a);
    static const char* viive[] = { "", "", "viive=kasetti:.18", "viive=perus:.22", "viive=kasetti:.2" }; static const char* kaiku[] = { "", "kaiku=levy:.2", "kaiku=sali:.28", "kaiku=meri:.3", "kaiku=levy:.3" }; static const char* liike[] = { "", "", "liike=juno:.3", "liike=ensemble:.35" }; Random r ((int64) s);
    const bool kuiva = a["mono"] > 0.5; kh::ui::asetaEfektit (apvts, kuiva ? std::string (viive[r.nextInt (4)]) : std::string (liike[r.nextInt (4)]) + " " + viive[r.nextInt (5)] + " " + kaiku[r.nextInt (5)]);
}
void PallomeriProcessor::muunna() { talletaPalautus(); auto a = arvot(); pm::muunnelma (a, arpaluku()); aseta (a); }
void PallomeriProcessor::lisaaB() { if (get ("bee") > 0.5) return; talletaPalautus(); auto a = arvot(); pm::peiliB (a); a["bee"] = 1; aseta (a); }
int PallomeriProcessor::lisaaPallo (int e)
{
    for (int i = 0; i < pm::kPalloja; ++i) if (get (pm::pid (i, "on")) < 0.5)
    {
        talletaPalautus(); auto a = arvot(); auto s = [&] (const char* k, double v) { a[pm::pid (i, k)] = v; }; s ("emo", e + 1); s ("suh", pm::suhdeIndeksi (e < 0 ? 1 : 2)); s ("hie", 0); s ("aal", 0); s ("pan", 0); s ("maa", e < 0 ? 0.7 : 0.35); s ("kes", e < 0 ? 0.55 : 0.35 + 0.08 * i); s ("ros", 0); for (auto k : { "maa", "kes", "ros" }) a[pm::pid (i, (std::string (k) + "b").c_str())] = a[pm::pid (i, k)]; s ("on", 1); aseta (a); return i;
    }
    return -1;
}
void PallomeriProcessor::poistaPallo (int i)
{
    auto a = arvot(); int n = 0, vedessa = 0; const auto p = nykyinen(); for (int k = 0; k < pm::kPalloja; ++k) if (p.p[(size_t) k].on) { ++n; if (k != i && pm::emo (p.p, k) < 0) ++vedessa; } if (n < 2 || a[pm::pid (i, "on")] < 0.5) return;
    talletaPalautus(); const int e = pm::emo (p.p, i); a[pm::pid (i, "on")] = 0; bool peri = vedessa == 0; for (int k = 0; k < pm::kPalloja; ++k) if (k != i && p.p[(size_t) k].on && pm::emo (p.p, k) == i) { a[pm::pid (k, "emo")] = e + 1; if (peri) peri = false; } aseta (a);
}
void PallomeriProcessor::talletaPalautus() { auto t = apvts.copyState(); t.setProperty ("ohjelma", ohjelma, nullptr); historia.push_back (t); if (historia.size() > 40) historia.erase (historia.begin()); }
bool PallomeriProcessor::palauta() { if (historia.empty()) return false; auto t = historia.back(); historia.pop_back(); apvts.replaceState (t.createCopy()); ohjelma = jlimit (0, getNumPrograms() - 1, (int) t.getProperty ("ohjelma", 0)); ++muutos; return true; }
void PallomeriProcessor::setCurrentProgram (int i) { ohjelma = jlimit (0, getNumPrograms() - 1, i); const auto& p = pm::presetit()[(size_t) ohjelma]; aseta (pm::presetinArvot (p)); kh::ui::asetaEfektit (apvts, std::string (p.efektit)); }
void PallomeriProcessor::getStateInformation (MemoryBlock& d) { auto t = apvts.copyState(); t.setProperty ("ohjelma", ohjelma, nullptr); if (auto x = t.createXml()) copyXmlToBinary (*x, d); }
void PallomeriProcessor::setStateInformation (const void* d, int n) { if (auto x = getXmlFromBinary (d, n)) if (x->hasTagName (apvts.state.getType())) { apvts.replaceState (ValueTree::fromXml (*x)); ohjelma = jlimit (0, getNumPrograms() - 1, (int) apvts.state.getProperty ("ohjelma", 0)); ++muutos; } }
AudioProcessorEditor* PallomeriProcessor::createEditor() { return new PallomeriEditor (*this); }
#ifndef PM_NO_PLUGIN_ENTRY
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PallomeriProcessor(); }
#endif
