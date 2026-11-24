#pragma once

#include "PluginProcessor.h"

//==============================================================================
// Faceplate finishes and colours
namespace ui
{
    // Order matters: sessions store the index. Add new finishes at the end.
    enum Finish { silver = 0, gunmetalBlue, burntOrange, vintage, glacierBlue, pecan, enamelCream, enamelBlack, numFinishes };

    struct Palette
    {
        juce::String name;
        juce::Colour plate;       // brushed metal base colour
        juce::Colour ink;         // printed legends
        juce::Colour engraveHi;   // engraving highlight (below the ink)
        juce::Colour engraveLo;   // engraving shadow (above the ink)
        bool aged = false;        // patina and darker edges (Vintage)
        bool enamel = false;      // smooth polished enamel instead of brushed metal
    };

    const Palette& palette (int finish);

    // LED colours
    const juce::Colour ledRed    { 0xffff3b2f };
    const juce::Colour ledBlue   { 0xff3fb8ff };
    const juce::Colour ledGreen  { 0xff5cff6e };
    const juce::Colour ledAmber  { 0xffffb020 };

    // Screen colours
    const juce::Colour screenSib  { 0xffff7a59 };
    const juce::Colour screenPlos { 0xff4cc9f0 };
    const juce::Colour lcdGreen   { 0xff9dff8a };

    void drawEngraved (juce::Graphics&, const juce::String&, juce::Rectangle<float>, const juce::Font&,
                       juce::Justification, const Palette&);
    void drawLed (juce::Graphics&, juce::Point<float> centre, float radius, juce::Colour, bool lit);
    void drawScrew (juce::Graphics&, juce::Point<float> centre, float radius, float angle);
    juce::Image makeBrushedMetal (juce::Colour base, int w, int h, juce::uint32 seed);
    juce::Image makePolishedEnamel (juce::Colour base, int w, int h);
    juce::Image makePlate (int finish, int w, int h);
}

//==============================================================================
class SoftSpokenLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SoftSpokenLookAndFeel();
    void setFinish (int f);
    const ui::Palette& pal() const { return ui::palette (finish); }

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int w, int h) override;

private:
    int finish = ui::silver;
};

//==============================================================================
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const char* paramId, const juce::String& name, juce::Colour pointer);
    void resized() override;
    void paint (juce::Graphics&) override;
    juce::Slider slider;
private:
    juce::String name;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// Machined push button with a built-in LED.
class MetalButton : public juce::Button
{
public:
    MetalButton (const juce::String& text, juce::Colour led, bool showLed = true);
    void paintButton (juce::Graphics&, bool over, bool down) override;
    juce::Colour ledColour;
    bool showLed;
    bool ledOverride = false, ledOverrideState = false;   // LED driven by something other than toggle state
};

// Round finish selector (a little brushed disc in the finish's colour).
class FinishSwatch : public juce::Button
{
public:
    explicit FinishSwatch (int f) : juce::Button (ui::palette (f).name), finish (f) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
    const int finish;
};

class LedMeter : public juce::Component
{
public:
    LedMeter (juce::String label, juce::Colour lo, juce::Colour hi, float maxValue, bool percent)
        : label (std::move (label)), lo (lo), hi (hi), maxV (maxValue), percent (percent) {}
    void setValue (float v);
    void paint (juce::Graphics&) override;
private:
    juce::String label;
    juce::Colour lo, hi;
    float maxV, shown = 0, peak = 0;
    int peakHold = 0;
    bool percent;
};

class Screen : public juce::Component
{
public:
    explicit Screen (SoftSpokenProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    juce::String status;
private:
    SoftSpokenProcessor& proc;
};

class HelpOverlay : public juce::Component
{
public:
    HelpOverlay();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override { setVisible (false); }
    juce::TextEditor text;
    MetalButton close { "CLOSE", ui::ledGreen, false };
    static juce::String instructions();
};

//==============================================================================
class SoftSpokenEditor : public juce::AudioProcessorEditor,
                         private juce::Timer
{
public:
    explicit SoftSpokenEditor (SoftSpokenProcessor&);
    ~SoftSpokenEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int kBaseW = 900, kBaseH = 600;

    void setFinish (int f, bool rememberAsDefault = false);
    int getFinish() const { return finish; }
    void showInstructions (bool show) { help.setVisible (show); if (show) help.toFront (false); }

private:
    class Content : public juce::Component
    {
    public:
        explicit Content (SoftSpokenEditor& e) : ed (e) {}
        void paint (juce::Graphics& g) override { ed.paintPlate (g); }
        void resized() override { ed.layoutContent(); }
        void mouseDown (const juce::MouseEvent& e) override { ed.plateClicked (e); }
        SoftSpokenEditor& ed;
    };

    void plateClicked (const juce::MouseEvent&);
    static int loadDefaultFinish();
    static void saveDefaultFinish (int);

    void paintPlate (juce::Graphics&);
    void layoutContent();
    void timerCallback() override;
    void setListen (int mode);

    SoftSpokenProcessor& proc;
    SoftSpokenLookAndFeel lnf;
    Content content { *this };
    juce::TooltipWindow tooltips { this, 700 };

    int finish = ui::silver;
    juce::Image brushed;

    MetalButton learnButton { "LEARN", ui::ledGreen };
    Screen screen { proc };

    MetalButton essOnButton { "ON", ui::ledRed }, essModeButton { "WIDE", ui::ledAmber }, essListenButton { "LISTEN", ui::ledAmber };
    Knob essThresh, essRange, essFreq;
    LedMeter essMeter { "REDUCTION", ui::ledAmber, ui::ledRed, 18.0f, false };

    MetalButton plosOnButton { "ON", ui::ledBlue }, plosListenButton { "LISTEN", ui::ledAmber };
    Knob plosThresh, plosCut;
    LedMeter plosMeter { "POP FILTER", ui::ledBlue, ui::ledBlue.brighter (0.4f), 1.0f, true };

    Knob output;

    std::array<std::unique_ptr<FinishSwatch>, ui::numFinishes> swatches;
    MetalButton helpButton { "?  INSTRUCTIONS", ui::ledGreen, false };
    HelpOverlay help;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> essOnAtt, essModeAtt, plosOnAtt;

    // layout (base coordinates)
    juce::Rectangle<int> essPanel, plosPanel, outPanel;
    float pulse = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SoftSpokenEditor)
};
