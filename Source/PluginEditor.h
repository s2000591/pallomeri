#pragma once
#include <map>
#include "PluginProcessor.h"
#include "ui/Meri.h"

class PallomeriEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PallomeriEditor (PallomeriProcessor&);
    ~PallomeriEditor() override;
    void paint (juce::Graphics& g) override { g.fillAll (pm::ui::kPohja); }
    void resized() override;
    void sivu (int);                    // 0 = meri, 1 = efektit
    void valitsePallo (int);
    void pollNow (double dt = 1 / 30.0) { paivita(); meri.askel (dt); }
    Meri& maisema() { return meri; }
    static constexpr int W = 1100, H = 800;
private:
    using S = juce::AudioProcessorValueTreeState;
    struct Nuppi { juce::Slider s; juce::Label l; std::unique_ptr<S::SliderAttachment> a; juce::String id; };
    struct Valinta { juce::ComboBox b; std::unique_ptr<S::ComboBoxAttachment> a; juce::String id; };
    void timerCallback() override { pollNow(); }
    void paivita();
    Nuppi& nuppi (const juce::String& avain, const char* nimi, const char* ohje);
    void sido (Nuppi&, const juce::String& id); void sido (Valinta&, const juce::String& id);
    void pane (const juce::String& avain, int x, int y, int k = 62);
    PallomeriProcessor& proc; pm::ui::Look look; juce::Component sisus; Meri meri; kh::ui::EfektiPaneeli efektit;
    juce::GroupComponent gPallo, gMakro, gLiike, gSoitto; std::map<juce::String, std::unique_ptr<Nuppi>> nupit; Valinta suhde, aalto, kohde, liike, tahti;
    juce::ComboBox preset, laji; juce::TextButton ed, se, arpa, muunna, palaa, hifi, vanha, sivuMeri, sivuFx, lisaa, poista, a, b, mono; juce::Slider morf; std::unique_ptr<S::SliderAttachment> morfA; std::unique_ptr<S::ButtonAttachment> monoA; juce::Label logo, versio, abTeksti;
    juce::MidiKeyboardComponent koskettimet; juce::TooltipWindow vihjeet { this, 600 }; int muutos = -1, nytSivu = 0, muok = -1; bool pikselit = false;
};
