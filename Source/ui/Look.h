#pragma once
// Ulkoasu: meren pohja, auringonlaskun korostus. Vanhassa moodissa sama paletti ja pikselifontti.
#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"
#include "ui/Tooltip.h"

namespace pm::ui
{
inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
inline juce::String u8 (const std::string& s) { return juce::String::fromUTF8 (s.c_str()); }
const juce::Colour kPohja { 0xff123038 }, kLevy { 0xff1a3f48 }, kViiva { 0xff3f626a }, kTeksti { 0xfffff3ea }, kHimmea { 0xffc9bcc4 }, kAurinko { 0xffffb48a }, kTumma { 0xff0c2229 };
inline bool& pikselit() { static bool b = false; return b; }
inline juce::Font fontti (float h, bool vahva = false)
{
    static auto a = juce::Typeface::createSystemTypefaceFor (BinaryData::FigtreeRegular_ttf, BinaryData::FigtreeRegular_ttfSize), b = juce::Typeface::createSystemTypefaceFor (BinaryData::FigtreeSemiBold_ttf, BinaryData::FigtreeSemiBold_ttfSize), c = juce::Typeface::createSystemTypefaceFor (BinaryData::VT323Regular_ttf, BinaryData::VT323Regular_ttfSize);
    return pikselit() ? juce::Font (juce::FontOptions (c).withHeight (h * 1.22f)) : juce::Font (juce::FontOptions (vahva ? b : a).withHeight (h));
}
inline juce::Font otsikko (float h)
{
    static auto a = juce::Typeface::createSystemTypefaceFor (BinaryData::FrauncesMedium_ttf, BinaryData::FrauncesMedium_ttfSize); return pikselit() ? fontti (h) : juce::Font (juce::FontOptions (a).withHeight (h));
}
inline float savy (double suhde) { double l = std::log2 (suhde); l -= std::floor (l); return (float) std::fmod (28.0 / 360.0 + l, 1.0); }      // sama väri oktaaveille

class Look : public juce::LookAndFeel_V4
{
public:
    Look()
    {
        using namespace juce; setColour (ComboBox::textColourId, kTeksti); setColour (ComboBox::arrowColourId, kAurinko); setColour (PopupMenu::backgroundColourId, kTumma); setColour (PopupMenu::textColourId, kTeksti); setColour (PopupMenu::highlightedBackgroundColourId, kAurinko); setColour (PopupMenu::highlightedTextColourId, kTumma);
        setColour (Label::textColourId, kHimmea); setColour (TextButton::textColourOffId, kTeksti); setColour (TextButton::textColourOnId, kTumma); setColour (Slider::textBoxTextColourId, kTeksti); setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack); setColour (GroupComponent::textColourId, kHimmea);
        setColour (TextEditor::backgroundColourId, kTumma); setColour (TextEditor::textColourId, kTeksti); setColour (TextEditor::outlineColourId, kViiva); setColour (Label::textWhenEditingColourId, kTeksti); setColour (Label::backgroundWhenEditingColourId, kTumma);
    }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return fontti (15); }
    juce::Font getPopupMenuFont() override { return fontti (16); }
    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return fontti (juce::jmin (15.0f, (float) h * 0.55f), true); }
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
    {
        using namespace juce; const auto r = Rectangle<int> (x, y, w, h).toFloat().reduced (4); const float R = jmin (r.getWidth(), r.getHeight()) * 0.5f, t = pikselit() ? 4.0f : 3.2f; const auto c = r.getCentre(); const float a = a0 + pos * (a1 - a0); const auto v = s.isEnabled() ? s.findColour (Slider::thumbColourId, true) : kViiva; const auto vari = s.isColourSpecified (Slider::thumbColourId) ? v : kAurinko;
        const bool kaksi = s.getMinimum() < 0; const float n = kaksi ? (a0 + a1) * 0.5f : a0; Path p; p.addCentredArc (c.x, c.y, R - 2, R - 2, 0, a0, a1, true); g.setColour (kViiva); g.strokePath (p, { t, PathStrokeType::curved, PathStrokeType::rounded });
        Path q; q.addCentredArc (c.x, c.y, R - 2, R - 2, 0, jmin (n, a), jmax (n, a), true); g.setColour (vari); g.strokePath (q, { t, PathStrokeType::curved, PathStrokeType::rounded });
        const float k = R - 9; g.setGradientFill (ColourGradient (kLevy.brighter (0.35f), c.x - k * 0.4f, c.y - k * 0.7f, kTumma, c.x + k * 0.5f, c.y + k, true)); g.fillEllipse (Rectangle<float> (2 * k, 2 * k).withCentre (c)); g.setColour (kTeksti); const auto o = c.getPointOnCircumference (k - 5, a); g.fillEllipse (Rectangle<float> (5, 5).withCentre (o));
        if (s.isMouseOverOrDragging()) { g.setFont (fontti (13, true)); g.drawText (s.getTextFromValue (s.getValue()), Rectangle<float> (w + 24.0f, 18).withCentre (c), Justification::centred, false); }
    }
    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider&) override
    { using namespace juce; const float m = (float) y + (float) h * 0.5f; g.setColour (kViiva); g.fillRoundedRectangle ((float) x, m - 2, (float) w, 4, 2); g.setColour (kAurinko); g.fillEllipse (Rectangle<float> (16, 16).withCentre ({ pos, m })); }
    void drawGroupComponentOutline (juce::Graphics& g, int w, int h, const juce::String& t, const juce::Justification&, juce::GroupComponent& c) override
    { using namespace juce; const auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f); g.setColour (kLevy.withAlpha (c.getProperties().contains ("area") ? 0.82f : 0.55f)); g.fillRoundedRectangle (r, pikselit() ? 0.0f : 10.0f); g.setColour (kTeksti); g.setFont (fontti (14.5f, true)); g.drawText (t, 12, 4, w - 24, 18, Justification::centredLeft, false); }
    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b) override
    { using namespace juce; const auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f); const float k = pikselit() ? 0.0f : 8.0f; g.setColour (kTumma); g.fillRoundedRectangle (r, k); g.setColour (b.hasKeyboardFocus (true) ? kTeksti : kViiva); g.drawRoundedRectangle (r, k, 1); Path p; const float X = (float) w - 14, Y = (float) h * 0.5f; p.addTriangle (X - 4, Y - 2, X + 4, Y - 2, X, Y + 4); g.setColour (kAurinko); g.fillPath (p); }
    void positionComboBoxText (juce::ComboBox& b, juce::Label& l) override { l.setBounds (6, 1, b.getWidth() - 26, b.getHeight() - 2); l.setFont (getComboBoxFont (b)); }
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    { using namespace juce; const auto r = b.getLocalBounds().toFloat().reduced (0.5f); const float k = pikselit() ? 0.0f : jmin (9.0f, r.getHeight() * 0.5f); g.setColour (b.getToggleState() ? kAurinko : down ? kViiva : over ? kLevy.brighter (0.2f) : kLevy); g.fillRoundedRectangle (r, k); g.setColour (b.hasKeyboardFocus (true) ? kTeksti : kViiva); g.drawRoundedRectangle (r, k, 1); }
    void fillTextEditorBackground (juce::Graphics& g, int, int, juce::TextEditor&) override { g.fillAll (kTumma); }
    juce::Rectangle<int> getTooltipBounds (const juce::String& t, juce::Point<int> p, juce::Rectangle<int> a) override { return kh::ui::tooltipBounds (t, p, a); }
    void drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h) override { kh::ui::drawTooltip (*this, g, t, w, h); }
private:
    static float jmin (float a, float b) { return std::min (a, b); }
};
} // namespace pm::ui
