#pragma once
// Merimaisema: pallot ovat syntikan algoritmi. Paikka = määrä ja kesto, väri = suhde, pallon sisällä sen oma aaltomuoto.
#include "../PluginProcessor.h"
#include "Look.h"

class Meri : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Meri (PallomeriProcessor& p) : proc (p) { setOpaque (true); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics&) override;
    void resized() override { tausta = {}; }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void askel (double dt);                 // ruudunpäivitys
    void sijoita (int i, float x, float y, bool vainEtaisyys = false, bool vainKesto = false);
    juce::Point<float> koti (const pm::Param&, int i) const;
    int valittu = 0; std::function<void (int)> valitse; bool himmea = false;
    int muokattava() const { return proc.get ("bee") > 0.5 && proc.get ("ase") > 0.5 ? 1 : 0; }

private:
    struct Kuva { std::array<juce::Point<float>, pm::kPalloja> p; };
    static float sade (double suhde) { return juce::jlimit (17.0f, 39.0f, 33.0f - 5.0f * (float) std::log2 (suhde)); }
    float vesi() const { return (float) getHeight() * 0.70f; }
    float ulottuma() const { return juce::jmin ((float) getWidth() * 0.26f, (float) getHeight() * 0.60f); }
    int osuu (juce::Point<float>) const;
    pm::Param asetelma (int ab) const;
    juce::Point<float> paikka (const pm::Param&, int i) const;
    void maalaa (juce::Graphics&, bool karkea);
    void maalaaTausta (juce::Graphics&);
    void pikseliAallot (float skaala);
    static constexpr float kVasen = 56, kOikea = 214;      // oikealle jää tila hitaiden pallojen seuralaisille
    void pallo (juce::Graphics&, const pm::Param&, int i, juce::Point<float>, float alfa, bool peili);
    double aalto (const pm::Param&, int i, double x) const;
    void revontulet (juce::Graphics&);
    juce::String s (int i, const char* k) const { return pm::pid (i, k); }
    juce::String sAB (int i, const char* k) const { return juce::String (pm::pid (i, k)) + (muokattava() ? "b" : ""); }

    PallomeriProcessor& proc; juce::Image tausta, pieni, iso; float taustaK = -1, taustaS = 0; double aika = 0; float taso = 0, revo = 0; int veto = -1, alla = -1; juce::Point<float> tartunta; juce::String muokkausId[2];
};
