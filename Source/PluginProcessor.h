#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Presetit.h"
#include "SafetyChain.h"
#include "ui/EfektiPaneeli.h"

class PallomeriProcessor : public juce::AudioProcessor
{
public:
    PallomeriProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Pallomeri"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }
    int getNumPrograms() override { return (int) pm::presetit().size(); }
    int getCurrentProgram() override { return ohjelma; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int i) override { return juce::String::fromUTF8 (pm::presetit()[(size_t) juce::jlimit (0, getNumPrograms() - 1, i)].nimi); }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // viestisäie
    void set (const juce::String& id, double v);
    double get (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }
    pm::Arvot arvot() const;
    void aseta (const pm::Arvot&);
    void arvo (int laji);
    void muunna();
    void lisaaB();                          // ottaa toisen asetelman käyttöön nykyisen kopiona
    int lisaaPallo (int emo);               // palauttaa uuden pallon numeron tai -1
    void poistaPallo (int i);
    void talletaPalautus();
    bool palauta();
    bool voiPalauttaa() const { return ! historia.empty(); }
    pm::Param nykyinen (double* morf = nullptr) const;      // parametrit sellaisina kuin ne nyt soivat (pyörä mukana)

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState nappaimet;
    std::atomic<int> muutos { 0 };
    // näyttö (äänisäie kirjoittaa)
    std::array<std::atomic<float>, pm::kPalloja> hehku {}, meriX {}, meriY {}, liikeS {}, liikeA {}, osuma {};
    std::atomic<float> pyora { 0 }, taso { 0 };
    static constexpr int kNaytto = 1024; std::array<std::atomic<float>, kNaytto> aalto {}; std::atomic<int> aaltoP { 0 };

private:
    pm::Moottori moottori; kh::SafetyChain turva; std::vector<std::atomic<float>*> raaka; kh::ui::EfektiSilta fx { apvts };
    std::vector<juce::ValueTree> historia; int ohjelma = 0; double paine = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PallomeriProcessor)
};
