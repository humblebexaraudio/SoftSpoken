#include "PluginEditor.h"
#include "BexarLogo.h"

using namespace juce;

//==============================================================================
// Palette and drawing helpers
const ui::Palette& ui::palette (int f)
{
    static const Palette p[] = {
        { "Silver",        Colour (0xffc4c7cb), Colour (0xff1d2024), Colours::white.withAlpha (0.55f), Colours::black.withAlpha (0.10f), false },
        { "Gunmetal Blue", Colour (0xff3e4b5a), Colour (0xffe9eef4), Colours::white.withAlpha (0.08f), Colours::black.withAlpha (0.45f), false },
        { "Burnt Orange",  Colour (0xffb5572b), Colour (0xfffff4ea), Colours::white.withAlpha (0.10f), Colours::black.withAlpha (0.40f), false },
        { "Vintage",       Colour (0xffbca67c), Colour (0xff2e2014), Colours::white.withAlpha (0.40f), Colours::black.withAlpha (0.12f), true  },
        { "Glacier Blue",  Colour (0xffa9c6d8), Colour (0xff13222d), Colours::white.withAlpha (0.50f), Colours::black.withAlpha (0.10f), false },
        { "Pecan",         Colour (0xff7b4a2b), Colour (0xfff6e9d8), Colours::white.withAlpha (0.08f), Colours::black.withAlpha (0.45f), false },
        { "Polished Enamel Cream", Colour (0xffece2cc), Colour (0xff2a231d), Colours::white.withAlpha (0.30f), Colours::transparentBlack, false, true },
        { "Polished Enamel Black", Colour (0xff141518), Colour (0xffede8de), Colours::transparentBlack, Colours::black.withAlpha (0.50f), false, true },
    };
    return p[jlimit (0, (int) numFinishes - 1, f)];
}

void ui::drawEngraved (Graphics& g, const String& text, Rectangle<float> r, const Font& font,
                       Justification j, const Palette& pal)
{
    g.setFont (font);
    g.setColour (pal.engraveHi);
    g.drawText (text, r.translated (0.0f, 1.0f), j, false);
    g.setColour (pal.engraveLo);
    g.drawText (text, r.translated (0.0f, -0.7f), j, false);
    g.setColour (pal.ink);
    g.drawText (text, r, j, false);
}

void ui::drawLed (Graphics& g, Point<float> c, float r, Colour col, bool lit)
{
    // chrome bezel
    g.setGradientFill (ColourGradient (Colour (0xffe8e9eb), c.x, c.y - r * 1.6f, Colour (0xff55585e), c.x, c.y + r * 1.6f, false));
    g.fillEllipse (c.x - r * 1.45f, c.y - r * 1.45f, r * 2.9f, r * 2.9f);
    g.setColour (Colours::black.withAlpha (0.7f));
    g.fillEllipse (c.x - r * 1.12f, c.y - r * 1.12f, r * 2.24f, r * 2.24f);

    if (lit)
    {
        // bloom
        for (int i = 4; i >= 1; --i)
        {
            const float rr = r * (1.0f + 0.9f * (float) i);
            g.setColour (col.withAlpha (0.07f));
            g.fillEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2);
        }
        g.setGradientFill (ColourGradient (col.brighter (0.9f), c.x - r * 0.3f, c.y - r * 0.3f, col.darker (0.2f), c.x + r, c.y + r, true));
    }
    else
    {
        g.setGradientFill (ColourGradient (col.withMultipliedBrightness (0.35f).withMultipliedSaturation (0.6f), c.x - r * 0.3f, c.y - r * 0.3f,
                                           col.withMultipliedBrightness (0.12f), c.x + r, c.y + r, true));
    }
    g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);

    // lens highlight
    g.setColour (Colours::white.withAlpha (lit ? 0.75f : 0.35f));
    g.fillEllipse (c.x - r * 0.55f, c.y - r * 0.65f, r * 0.55f, r * 0.4f);
}

void ui::drawScrew (Graphics& g, Point<float> c, float r, float angle)
{
    // countersink shadow
    g.setColour (Colours::black.withAlpha (0.35f));
    g.fillEllipse (c.x - r - 1.5f, c.y - r - 0.5f, (r + 1.5f) * 2, (r + 1.5f) * 2);
    g.setColour (Colours::white.withAlpha (0.35f));
    g.drawEllipse (c.x - r - 1.5f, c.y - r - 1.5f, (r + 1.5f) * 2, (r + 1.5f) * 2, 0.8f);

    // head
    g.setGradientFill (ColourGradient (Colour (0xfff4f5f6), c.x - r * 0.5f, c.y - r * 0.8f, Colour (0xff6b6e74), c.x + r * 0.6f, c.y + r, false));
    g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
    g.setColour (Colours::black.withAlpha (0.5f));
    g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 0.8f);

    // Phillips cross
    const auto t = AffineTransform::rotation (angle).translated (c.x, c.y);
    Path slot;
    slot.addRoundedRectangle (-r * 0.72f, -r * 0.13f, r * 1.44f, r * 0.26f, r * 0.1f);
    slot.addRoundedRectangle (-r * 0.13f, -r * 0.72f, r * 0.26f, r * 1.44f, r * 0.1f);
    g.setColour (Colours::white.withAlpha (0.5f));
    g.fillPath (slot, t.translated (0.0f, 0.8f));
    g.setColour (Colour (0xff2a2c30));
    g.fillPath (slot, t);
}

// Smooth, glossy painted plate: soft top-to-bottom shading, a broad diagonal reflection and a
// very fine "orange peel" so it doesn't look flat. No brushing.
Image ui::makePolishedEnamel (Colour base, int w, int h)
{
    Image img (Image::RGB, w, h, false);
    Random rnd (0xe4a3e1);
    const float br = base.getFloatRed(), bg = base.getFloatGreen(), bb = base.getFloatBlue();
    const bool dark = base.getPerceivedBrightness() < 0.3f;
    Image::BitmapData bd (img, Image::BitmapData::writeOnly);
    for (int y = 0; y < h; ++y)
    {
        const float fy = (float) y / (float) h;
        for (int x = 0; x < w; ++x)
        {
            const float fx = (float) x / (float) w;
            const float shade = 1.04f - 0.10f * fy + 0.004f * (rnd.nextFloat() - 0.5f);
            const float band  = (fx * 0.62f + fy * 0.38f - 0.30f) / 0.11f;          // diagonal reflection
            const float spec  = (dark ? 0.10f : 0.07f) * std::exp (-band * band)
                              + (dark ? 0.05f : 0.03f) * std::exp (-std::pow ((fy - 0.04f) / 0.05f, 2.0f)); // top-edge gloss
            bd.setPixelColour (x, y, Colour::fromFloatRGBA (jlimit (0.0f, 1.0f, br * shade + spec),
                                                            jlimit (0.0f, 1.0f, bg * shade + spec),
                                                            jlimit (0.0f, 1.0f, bb * shade + spec), 1.0f));
        }
    }
    return img;
}

Image ui::makePlate (int f, int w, int h)
{
    const auto& p = palette (f);
    return p.enamel ? makePolishedEnamel (p.plate, w, h)
                    : makeBrushedMetal (p.plate, w, h, 0x5eed + (uint32) f);
}

Image ui::makeBrushedMetal (Colour base, int w, int h, uint32 seed)
{
    Image img (Image::RGB, w, h, false);
    Random rnd ((int64) seed);
    std::vector<float> noise ((size_t) w), blur ((size_t) w);
    const int radius = jmax (8, w / 60);
    const float br = base.getFloatRed(), bg = base.getFloatGreen(), bb = base.getFloatBlue();

    Image::BitmapData bd (img, Image::BitmapData::writeOnly);
    float rowWander = 0.0f;
    for (int y = 0; y < h; ++y)
    {
        rowWander = 0.9f * rowWander + 0.1f * (rnd.nextFloat() * 2.0f - 1.0f);
        for (auto& n : noise) n = rnd.nextFloat() * 2.0f - 1.0f;

        // long horizontal streaks: running box blur of the noise
        float acc = 0.0f;
        for (int x = -radius; x <= radius; ++x) acc += noise[(size_t) ((x + w) % w)];
        for (int x = 0; x < w; ++x)
        {
            blur[(size_t) x] = acc / (float) (2 * radius + 1);
            acc += noise[(size_t) ((x + radius + 1) % w)] - noise[(size_t) ((x - radius + w) % w)];
        }

        const float fy = (float) y / (float) h;
        const float sheen = 0.07f * std::cos ((fy - 0.28f) * MathConstants<float>::pi * 1.3f)   // soft light band
                          - 0.05f * fy;                                                          // darker toward the bottom
        for (int x = 0; x < w; ++x)
        {
            const float fx = (float) x / (float) w;
            const float v = 1.0f + sheen + 0.05f * rowWander + 0.85f * blur[(size_t) x]
                          + 0.025f * noise[(size_t) x] + 0.025f * std::sin (fx * 3.1f + 0.4f);
            bd.setPixelColour (x, y, Colour::fromFloatRGBA (jlimit (0.0f, 1.0f, br * v),
                                                            jlimit (0.0f, 1.0f, bg * v),
                                                            jlimit (0.0f, 1.0f, bb * v), 1.0f));
        }
    }
    return img;
}

//==============================================================================
SoftSpokenLookAndFeel::SoftSpokenLookAndFeel()
{
    setFinish (ui::silver);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (TooltipWindow::backgroundColourId, Colour (0xff15171b));
    setColour (TooltipWindow::textColourId, Colours::white);
}

void SoftSpokenLookAndFeel::setFinish (int f)
{
    finish = f;
    setColour (Slider::textBoxTextColourId, pal().ink);
    setColour (Label::textColourId, pal().ink);
}

void SoftSpokenLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                              float startAngle, float endAngle, Slider& s)
{
    const auto& p = pal();
    const auto bounds = Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const auto c = bounds.getCentre();
    const float R  = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f - 1.0f;   // outer edge of the scale
    const float rk = R - 10.0f;                                                     // skirt radius
    const float rc = rk * 0.70f;                                                    // cap radius
    const float angle = startAngle + pos * (endAngle - startAngle);
    auto onCircle = [c] (float r, float a) { return Point<float> (c.x + r * std::sin (a), c.y - r * std::cos (a)); };

    // printed scale
    g.setColour (p.ink.withAlpha (s.isEnabled() ? 0.85f : 0.4f));
    for (int i = 0; i <= 10; ++i)
    {
        const float a = startAngle + (float) i / 10.0f * (endAngle - startAngle);
        const bool major = (i % 5) == 0;
        g.drawLine (Line<float> (onCircle (rk + 3.0f, a), onCircle (rk + (major ? 9.5f : 6.5f), a)), major ? 1.6f : 1.0f);
    }

    // drop shadow
    for (int i = 6; i >= 1; --i)
    {
        const float rr = rk + (float) i * 0.9f;
        g.setColour (Colours::black.withAlpha (0.05f));
        g.fillEllipse (c.x - rr, c.y - rr + 2.5f + (float) i * 0.6f, rr * 2, rr * 2);
    }

    // black skirt
    g.setGradientFill (ColourGradient (Colour (0xff44474c), c.x, c.y - rk, Colour (0xff0b0c0e), c.x, c.y + rk, false));
    g.fillEllipse (c.x - rk, c.y - rk, rk * 2, rk * 2);

    // knurled grip
    const int teeth = 60;
    for (int i = 0; i < teeth; ++i)
    {
        const float a = MathConstants<float>::twoPi * (float) i / (float) teeth + angle;
        const float light = 0.5f + 0.5f * std::cos (a + 0.8f);   // lit from the top-left
        g.setColour (Colours::white.withAlpha (0.05f + 0.13f * light));
        g.drawLine (Line<float> (onCircle (rc + 1.5f, a), onCircle (rk - 1.0f, a)), 1.1f);
    }

    // white line on the skirt
    g.setColour (Colour (0xfff2f2f2));
    g.drawLine (Line<float> (onCircle (rk * 0.80f, angle), onCircle (rk - 1.0f, angle)), 2.4f);

    // machined aluminium cap
    g.setGradientFill (ColourGradient (Colour (0xfff4f5f7), c.x - rc * 0.6f, c.y - rc * 0.9f,
                                       Colour (0xff7d8086), c.x + rc * 0.6f, c.y + rc * 0.9f, false));
    g.fillEllipse (c.x - rc, c.y - rc, rc * 2, rc * 2);

    // spun-metal sheen: bright and dark lobes, fixed to the light (they don't turn with the knob)
    Rectangle<float> capR (c.x - rc, c.y - rc, rc * 2, rc * 2);
    for (int i = 0; i < 2; ++i)
    {
        const float mid = -MathConstants<float>::pi * 0.25f + (float) i * MathConstants<float>::pi;
        Path bright; bright.addPieSegment (capR, mid - 0.32f, mid + 0.32f, 0.0f);
        g.setColour (Colours::white.withAlpha (0.28f));
        g.fillPath (bright);
        Path dark; dark.addPieSegment (capR, mid + 1.25f, mid + 1.9f, 0.0f);
        g.setColour (Colours::black.withAlpha (0.10f));
        g.fillPath (dark);
    }
    for (int i = 1; i <= 4; ++i)
    {
        const float rr = rc * (float) i / 4.5f;
        g.setColour (Colours::black.withAlpha (0.04f));
        g.drawEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2, 0.7f);
    }
    g.setColour (Colours::black.withAlpha (0.55f));
    g.drawEllipse (capR, 1.0f);
    Path rim; rim.addCentredArc (c.x, c.y, rc - 1.0f, rc - 1.0f, 0.0f, -2.2f, 0.6f, true);
    g.setColour (Colours::white.withAlpha (0.6f));
    g.strokePath (rim, PathStrokeType (1.0f));

    // indicator groove on the cap
    const auto pointer = s.findColour (Slider::rotarySliderFillColourId);
    g.setColour (Colours::black.withAlpha (0.35f));
    g.drawLine (Line<float> (onCircle (rc * 0.30f, angle), onCircle (rc * 0.88f, angle)).withShortenedStart (0.0f), 3.6f);
    g.setColour (s.isEnabled() ? pointer : pointer.withAlpha (0.35f));
    g.drawLine (Line<float> (onCircle (rc * 0.30f, angle), onCircle (rc * 0.88f, angle)), 2.2f);
}

Label* SoftSpokenLookAndFeel::createSliderTextBox (Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (Font (FontOptions (13.0f, Font::bold)));
    l->setJustificationType (Justification::centred);
    l->setColour (Label::textColourId, pal().ink);
    l->setColour (Label::outlineColourId, Colours::transparentBlack);
    l->setColour (Label::backgroundColourId, Colours::transparentBlack);
    l->setColour (Label::outlineWhenEditingColourId, pal().ink.withAlpha (0.5f));
    l->setColour (TextEditor::textColourId, Colours::white);
    l->setColour (TextEditor::backgroundColourId, Colour (0xff15171b));
    l->setColour (TextEditor::highlightColourId, ui::ledAmber.withAlpha (0.4f));
    return l;
}

void SoftSpokenLookAndFeel::drawTooltip (Graphics& g, const String& text, int w, int h)
{
    g.setColour (Colour (0xf015171b));
    g.fillRoundedRectangle (0, 0, (float) w, (float) h, 4.0f);
    g.setColour (Colours::white);
    g.setFont (Font (FontOptions (13.0f)));
    g.drawFittedText (text, Rectangle<int> (w, h).reduced (6, 3), Justification::centredLeft, 4);
}

//==============================================================================
Knob::Knob (AudioProcessorValueTreeState& state, const char* paramId, const String& n, Colour pointer)
    : name (n)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, 96, 18);
    slider.setColour (Slider::rotarySliderFillColourId, pointer);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    slider.setMouseDragSensitivity (220);
    addAndMakeVisible (slider);
    attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (state, paramId, slider);
    if (auto* p = state.getParameter (paramId))
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
}

void Knob::resized()
{
    slider.setBounds (getLocalBounds().withTrimmedTop (18));
}

void Knob::paint (Graphics& g)
{
    if (auto* l = dynamic_cast<SoftSpokenLookAndFeel*> (&getLookAndFeel()))
        ui::drawEngraved (g, name.toUpperCase(), getLocalBounds().removeFromTop (16).toFloat(),
                          Font (FontOptions (11.5f, Font::bold)).withExtraKerningFactor (0.12f),
                          Justification::centred, l->pal());
}

//==============================================================================
MetalButton::MetalButton (const String& text, Colour led, bool hasLed)
    : Button (text), ledColour (led), showLed (hasLed)
{
}

void MetalButton::paintButton (Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (2.0f, 2.0f);
    const float corner = 4.0f;

    // recess in the plate
    g.setColour (Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r.expanded (1.5f).translated (0, 0.5f), corner + 1.5f);
    g.setColour (Colours::white.withAlpha (0.3f));
    g.drawRoundedRectangle (r.expanded (1.5f).translated (0, 1.0f), corner + 1.5f, 0.8f);

    // cap
    auto cap = down ? r.reduced (0.5f).translated (0, 0.8f) : r;
    const Colour top = down ? Colour (0xffcfd1d5) : (over ? Colour (0xfff9fafb) : Colour (0xffeeeff1));
    const Colour bot = down ? Colour (0xff8e9196) : Colour (0xff9fa2a8);
    g.setGradientFill (ColourGradient (top, 0, cap.getY(), bot, 0, cap.getBottom(), false));
    g.fillRoundedRectangle (cap, corner);
    // fine horizontal brushing on the cap
    g.setColour (Colours::white.withAlpha (0.08f));
    for (float yy = cap.getY() + 2.0f; yy < cap.getBottom() - 1.0f; yy += 2.0f)
        g.drawHorizontalLine ((int) yy, cap.getX() + 2.0f, cap.getRight() - 2.0f);
    g.setColour (Colours::black.withAlpha (0.55f));
    g.drawRoundedRectangle (cap, corner, 1.0f);
    g.setColour (Colours::white.withAlpha (0.8f));
    g.drawLine (cap.getX() + corner, cap.getY() + 1.0f, cap.getRight() - corner, cap.getY() + 1.0f, 1.0f);

    auto content = cap.reduced (8.0f, 0.0f);
    if (showLed)
    {
        const float lr = jmin (4.5f, cap.getHeight() * 0.16f);
        const bool lit = ledOverride ? ledOverrideState : getToggleState();
        ui::drawLed (g, { content.getX() + lr + 2.0f, cap.getCentreY() }, lr, ledColour, lit);
        content.removeFromLeft (lr * 2.0f + 9.0f);
    }
    g.setColour (Colour (0xff202226).withAlpha (isEnabled() ? 1.0f : 0.4f));
    g.setFont (Font (FontOptions (jmin (13.0f, cap.getHeight() * 0.42f), Font::bold)).withExtraKerningFactor (0.08f));
    g.drawFittedText (getButtonText(), content.toNearestInt(), showLed ? Justification::centredLeft : Justification::centred, 1);
}

void FinishSwatch::paintButton (Graphics& g, bool over, bool)
{
    // small round colour chip
    auto r = getLocalBounds().toFloat().reduced (3.0f);
    const auto& p = ui::palette (finish);
    const auto col = p.plate;
    if (getToggleState())
    {
        g.setColour (ui::ledGreen.withAlpha (0.9f));
        g.drawEllipse (r.expanded (1.5f), 1.8f);
    }
    g.setColour (Colours::black.withAlpha (0.45f));
    g.fillEllipse (r.translated (0, 1.0f));
    if (p.enamel)
    {
        g.setColour (col);
        g.fillEllipse (r.reduced (1.0f));
        auto gloss = r.reduced (3.0f).removeFromTop (r.getHeight() * 0.38f);
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.75f), 0, gloss.getY(), Colours::white.withAlpha (0.0f), 0, gloss.getBottom(), false));
        g.fillEllipse (gloss);
    }
    else
    {
        g.setGradientFill (ColourGradient (col.brighter (0.45f), r.getX(), r.getY(), col.darker (0.45f), r.getRight(), r.getBottom(), false));
        g.fillEllipse (r.reduced (1.0f));
    }
    g.setColour ((col.getPerceivedBrightness() > 0.6f ? Colours::black : Colours::white).withAlpha (over ? 0.55f : 0.3f));
    g.drawEllipse (r.reduced (1.0f), 0.8f);
}

//==============================================================================
void LedMeter::setValue (float v)
{
    shown = v > shown ? v : shown + 0.3f * (v - shown);
    if (v >= peak) { peak = v; peakHold = 30; }
    else if (--peakHold < 0) peak = jmax (0.0f, peak - maxV * 0.03f);
    repaint();
}

void LedMeter::paint (Graphics& g)
{
    auto* l = dynamic_cast<SoftSpokenLookAndFeel*> (&getLookAndFeel());
    auto r = getLocalBounds().toFloat();
    auto top = r.removeFromTop (15.0f);
    if (l != nullptr)
    {
        const auto font = Font (FontOptions (10.5f, Font::bold)).withExtraKerningFactor (0.12f);
        ui::drawEngraved (g, label, top, font, Justification::centredLeft, l->pal());
        const String val = percent ? String (roundToInt (shown * 100.0f)) + " %" : String (shown, 1) + " dB";
        ui::drawEngraved (g, val, top, font, Justification::centredRight, l->pal());
    }
    r.removeFromTop (3.0f);

    // dark window
    auto win = r.removeFromTop (14.0f);
    g.setColour (Colours::white.withAlpha (0.35f));
    g.fillRoundedRectangle (win.translated (0, 1.0f), 3.0f);
    g.setColour (Colour (0xff0d0e10));
    g.fillRoundedRectangle (win, 3.0f);

    constexpr int segs = 16;
    auto inner = win.reduced (4.0f, 3.5f);
    const float gap = 2.5f;
    const float sw = (inner.getWidth() - gap * (segs - 1)) / (float) segs;
    const int litCount = roundToInt (jlimit (0.0f, 1.0f, shown / maxV) * segs);
    const int peakSeg  = jlimit (-1, segs - 1, roundToInt (peak / maxV * segs) - 1);
    for (int i = 0; i < segs; ++i)
    {
        const float t = (float) i / (float) (segs - 1);
        const Colour c = lo.interpolatedWith (hi, t * t);
        const bool lit = i < litCount || (i == peakSeg && peak > 0.001f);
        Rectangle<float> seg (inner.getX() + (float) i * (sw + gap), inner.getY(), sw, inner.getHeight());
        if (lit)
        {
            g.setColour (c.withAlpha (0.25f));
            g.fillRoundedRectangle (seg.expanded (1.5f), 2.0f);
            g.setColour (c);
        }
        else
            g.setColour (c.withMultipliedBrightness (0.18f));
        g.fillRoundedRectangle (seg, 1.2f);
    }
}

//==============================================================================
void Screen::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();

    // bezel cut into the plate
    g.setColour (Colours::white.withAlpha (0.45f));
    g.fillRoundedRectangle (r.translated (0, 1.5f), 9.0f);
    g.setGradientFill (ColourGradient (Colour (0xff2b2d31), 0, r.getY(), Colour (0xff5a5d63), 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, 9.0f);

    auto glass = r.reduced (6.0f);
    g.setColour (Colour (0xff07090b));
    g.fillRoundedRectangle (glass, 5.0f);

    auto plot = glass.reduced (10.0f, 8.0f);
    plot.removeFromTop (16.0f);   // status line

    constexpr int kPoints = 800;   // 8 s at 100 Hz
    auto& core = proc.core;
    const int w = core.histWrite.load (std::memory_order_acquire);
    const int N = softspoken::Core::kHistorySize;

    g.setColour (ui::lcdGreen.withAlpha (0.05f));
    for (int s = 1; s < 8; ++s)
        g.drawVerticalLine ((int) (plot.getX() + plot.getWidth() * (float) s / 8.0f), plot.getY(), plot.getBottom());
    g.drawHorizontalLine ((int) plot.getCentreY(), plot.getX(), plot.getRight());

    const float midY = plot.getCentreY(), half = plot.getHeight() * 0.5f;
    Path level, sib, plos;
    level.startNewSubPath (plot.getX(), midY);
    sib.startNewSubPath (plot.getX(), plot.getY());
    plos.startNewSubPath (plot.getX(), plot.getBottom());
    std::vector<float> lv (kPoints);
    for (int i = 0; i < kPoints; ++i)
    {
        const int idx = ((w - kPoints + i) % N + N) % N;
        const float x = plot.getX() + plot.getWidth() * (float) i / (kPoints - 1);
        const float db = core.histLevelDb[(size_t) idx].load (std::memory_order_relaxed);
        lv[(size_t) i] = jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
        level.lineTo (x, midY - lv[(size_t) i] * half * 0.9f);
        sib.lineTo (x, plot.getY() + jlimit (0.0f, 1.0f, core.histSibGrDb[(size_t) idx].load (std::memory_order_relaxed) / 18.0f) * half * 0.8f);
        plos.lineTo (x, plot.getBottom() - jlimit (0.0f, 1.0f, core.histPlosive[(size_t) idx].load (std::memory_order_relaxed)) * half * 0.8f);
    }
    for (int i = kPoints - 1; i >= 0; --i)
        level.lineTo (plot.getX() + plot.getWidth() * (float) i / (kPoints - 1), midY + lv[(size_t) i] * half * 0.9f);
    level.closeSubPath();
    sib.lineTo (plot.getRight(), plot.getY()); sib.closeSubPath();
    plos.lineTo (plot.getRight(), plot.getBottom()); plos.closeSubPath();

    g.setColour (Colour (0xff8b96a0).withAlpha (0.45f)); g.fillPath (level);
    g.setColour (ui::screenSib.withAlpha (0.8f));        g.fillPath (sib);
    g.setColour (ui::screenPlos.withAlpha (0.8f));       g.fillPath (plos);

    const auto mono = Font (FontOptions (Font::getDefaultMonospacedFontName(), 11.5f, Font::bold));
    g.setFont (mono);
    g.setColour (ui::screenSib);
    g.drawText ("S REDUCTION", plot.withHeight (14.0f), Justification::topRight);
    g.setColour (ui::screenPlos);
    g.drawText ("POPS REMOVED", plot.withTrimmedTop (plot.getHeight() - 14.0f), Justification::bottomRight);

    g.setColour (proc.isLearning() ? ui::lcdGreen : ui::lcdGreen.withAlpha (0.75f));
    g.drawFittedText (status, glass.reduced (10.0f, 6.0f).withHeight (16.0f).toNearestInt(), Justification::centredLeft, 1, 0.8f);

    if (proc.isLearning())
    {
        g.setColour (ui::lcdGreen.withAlpha (0.6f));
        g.drawRoundedRectangle (glass.reduced (1.0f), 5.0f, 1.2f);
    }

    // glass reflection
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.07f), 0, glass.getY(),
                                       Colours::transparentWhite, 0, glass.getCentreY(), false));
    g.fillRoundedRectangle (glass.withHeight (glass.getHeight() * 0.5f), 5.0f);
}

//==============================================================================
String HelpOverlay::instructions()
{
    return String::fromUTF8 (
        "SOFTSPOKEN  -  QUICK INSTRUCTIONS\n"
        "Removes harsh S sounds (sibilance) and P/B pops (plosives) from a vocal.\n\n"
        "1. INSERT IT EARLY\n"
        "   Put SoftSpoken first on the vocal track, before any compressor or EQ boost.\n\n"
        "2. LEARN\n"
        "   Press LEARN (its LED blinks green) and play the vocal. A verse and a chorus is ideal.\n"
        "   Press it again to stop (it stops by itself after 60 s of singing).\n"
        "   SoftSpoken sets Freq, Threshold and Range for sibilance, and Threshold and Cutoff for\n"
        "   plosives. The screen shows what it found.\n\n"
        "3. CHECK WITH LISTEN\n"
        "   LISTEN in each section plays only what is being removed.\n"
        "   Sibilance LISTEN should play S sounds only; Plosives LISTEN should play thumps only.\n"
        "   Hear vowels or words?  Raise that section's THRESHOLD a little.\n"
        "   An S or pop slips through?  Lower THRESHOLD.\n"
        "   Turn LISTEN off when you're done.\n\n"
        "4. ADJUST TO TASTE\n"
        "   RANGE: how far an S is turned down. 4-6 dB sounds natural; 8-12 dB for a spitty take.\n"
        "   FREQ: centre of the S band. About 4-5 kHz for 'sh', 6-9 kHz for 's'.\n"
        "   WIDE: off = cut only around FREQ (most transparent). On = turn down everything above it.\n"
        "   CUTOFF: how high the pop filter sweeps. Raise it if pops still thump.\n"
        "   OUTPUT: level trim.\n\n"
        "THE SCREEN\n"
        "   Grey is the vocal (last 8 s). Coral from the top is S reduction.\n"
        "   Blue from the bottom is pops being removed.\n\n"
        "LEDS AND METERS\n"
        "   Red ON = de-esser on.  Blue ON = de-plosive on.  Amber = LISTEN or WIDE active.\n"
        "   REDUCTION meter = dB of S reduction.  POP FILTER meter = how far the filter has swept.\n\n"
        "TIPS\n"
        "   Knobs: drag up/down. Double-click resets. Click the number to type a value.\n"
        "   Resize: drag the bottom-right corner.\n"
        "   FINISH (small circles, bottom left): Silver, Gunmetal Blue, Burnt Orange,\n"
        "   Vintage, Glacier Blue, Pecan, Polished Enamel Cream or Polished Enamel Black.\n"
        "   It is saved with the session and becomes the default for new instances.\n"
        "   Right-clicking the faceplate gives the same choices.\n"
        "   Latency: 5 ms, compensated automatically by your DAW.\n\n"
        "Humble Bexar Audio");
}

HelpOverlay::HelpOverlay()
{
    text.setMultiLine (true, false);
    text.setReadOnly (true);
    text.setScrollbarsShown (true);
    text.setCaretVisible (false);
    text.setFont (Font (FontOptions (Font::getDefaultMonospacedFontName(), 13.0f, Font::plain)));
    text.setColour (TextEditor::backgroundColourId, Colour (0xff0b0d10));
    text.setColour (TextEditor::textColourId, ui::lcdGreen);
    text.setColour (TextEditor::outlineColourId, Colours::transparentBlack);
    text.setColour (TextEditor::focusedOutlineColourId, Colours::transparentBlack);
    text.setText (instructions(), false);
    addAndMakeVisible (text);
    close.onClick = [this] { setVisible (false); };
    addAndMakeVisible (close);
}

void HelpOverlay::paint (Graphics& g)
{
    g.fillAll (Colours::black.withAlpha (0.55f));
    auto r = getLocalBounds().toFloat().reduced (60.0f, 40.0f);
    g.setColour (Colour (0xff2a2d32));
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (Colours::white.withAlpha (0.2f));
    g.drawRoundedRectangle (r, 10.0f, 1.0f);
}

void HelpOverlay::resized()
{
    auto r = getLocalBounds().reduced (60, 40).reduced (14);
    close.setBounds (r.removeFromBottom (34).withSizeKeepingCentre (120, 32));
    r.removeFromBottom (10);
    text.setBounds (r);
}

//==============================================================================
SoftSpokenEditor::SoftSpokenEditor (SoftSpokenProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      essThresh  (p.apvts, ids::essThresh,  "Threshold", ui::ledRed),
      essRange   (p.apvts, ids::essRange,   "Range",     ui::ledRed),
      essFreq    (p.apvts, ids::essFreq,    "Freq",      ui::ledRed),
      plosThresh (p.apvts, ids::plosThresh, "Threshold", Colour (0xff1e8fd6)),
      plosCut    (p.apvts, ids::plosCut,    "Cutoff",    Colour (0xff1e8fd6)),
      output     (p.apvts, ids::output,     "Output",    Colour (0xff2a2c30))
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (content);

    learnButton.onClick = [this]
    {
        if (proc.isLearning()) proc.stopLearning();
        else                   proc.startLearning();
        timerCallback();
    };
    learnButton.ledOverride = true;
    content.addAndMakeVisible (learnButton);
    content.addAndMakeVisible (screen);

    for (auto* b : { &essOnButton, &essModeButton, &plosOnButton })
    {
        b->setClickingTogglesState (true);
        content.addAndMakeVisible (*b);
    }
    essOnButton.onClick  = [this] { content.repaint(); };
    plosOnButton.onClick = [this] { content.repaint(); };

    for (auto* b : { &essListenButton, &plosListenButton })
        content.addAndMakeVisible (*b);
    essListenButton.onClick  = [this] { setListen (essListenButton.getToggleState()  ? 0 : 1); };
    plosListenButton.onClick = [this] { setListen (plosListenButton.getToggleState() ? 0 : 2); };

    essOnAtt   = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, ids::essOn,   essOnButton);
    essModeAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, ids::essMode, essModeButton);
    plosOnAtt  = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, ids::plosOn,  plosOnButton);

    for (auto* k : { &essThresh, &essRange, &essFreq, &plosThresh, &plosCut, &output })
        content.addAndMakeVisible (*k);
    content.addAndMakeVisible (essMeter);
    content.addAndMakeVisible (plosMeter);

    for (int i = 0; i < ui::numFinishes; ++i)
    {
        swatches[(size_t) i] = std::make_unique<FinishSwatch> (i);
        swatches[(size_t) i]->onClick = [this, i] { setFinish (i, true); };
        swatches[(size_t) i]->setTooltip ("Faceplate finish: " + ui::palette (i).name);
        content.addAndMakeVisible (*swatches[(size_t) i]);
    }

    helpButton.onClick = [this] { showInstructions (! help.isVisible()); };
    content.addAndMakeVisible (helpButton);
    content.addChildComponent (help);

    essThresh.slider.setTooltip ("Level where de-essing starts. Lower catches more S sounds.");
    essRange.slider.setTooltip ("The most the S sounds are turned down.");
    essFreq.slider.setTooltip ("Centre of the sibilance band. Learn sets this.");
    essModeButton.setTooltip ("Off: cut only around Freq (Band). On: turn down everything above it (Wide).");
    plosThresh.slider.setTooltip ("Low-end level where de-popping starts. Lower is more sensitive.");
    plosCut.slider.setTooltip ("How high the filter sweeps on a pop. Higher removes more.");
    output.slider.setTooltip ("Output trim.");
    essListenButton.setTooltip ("Hear only what the de-esser is removing.");
    plosListenButton.setTooltip ("Hear only what the de-plosive is removing.");
    learnButton.setTooltip ("Press, play the vocal, press again. SoftSpoken measures the S sounds and pops and sets itself up.");
    helpButton.setTooltip ("Show the instructions.");

    // A session's own finish wins; new instances use the last finish picked anywhere.
    setFinish ((int) proc.apvts.state.getProperty ("finish", loadDefaultFinish()));

    setResizable (true, true);
    setResizeLimits (kBaseW / 2, kBaseH / 2, kBaseW * 2, kBaseH * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) kBaseW / kBaseH);
    setSize (kBaseW, kBaseH);

    startTimerHz (30);
    timerCallback();
}

SoftSpokenEditor::~SoftSpokenEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

static PropertiesFile::Options settingsOptions()
{
    PropertiesFile::Options o;
    o.applicationName     = "SoftSpoken";
    o.folderName          = "Humble Bexar Audio";
    o.filenameSuffix      = ".settings";
    o.osxLibrarySubFolder = "Application Support";   // ~/Library/Application Support/Humble Bexar Audio/SoftSpoken.settings
    return o;
}

int SoftSpokenEditor::loadDefaultFinish()
{
    PropertiesFile settings (settingsOptions());
    return jlimit (0, (int) ui::numFinishes - 1, settings.getIntValue ("defaultFinish", (int) ui::silver));
}

void SoftSpokenEditor::saveDefaultFinish (int f)
{
    PropertiesFile settings (settingsOptions());
    settings.setValue ("defaultFinish", f);
    settings.saveIfNeeded();
}

void SoftSpokenEditor::plateClicked (const MouseEvent& e)
{
    // Right-click anywhere on the plate, or click the SoftSpoken logo, to choose a finish.
    const bool onLogo = Rectangle<int> (44, 18, 200, 38).contains (e.getPosition());
    if (! e.mods.isPopupMenu() && ! onLogo) return;

    PopupMenu m;
    m.addSectionHeader ("Faceplate finish");
    for (int i = 0; i < ui::numFinishes; ++i)
        m.addItem (i + 1, ui::palette (i).name, true, i == finish);
    m.addSeparator();
    m.addItem (100, "Instructions...");
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&content).withMousePosition(),
                     [safe = Component::SafePointer<SoftSpokenEditor> (this)] (int r)
                     {
                         if (safe == nullptr || r == 0) return;
                         if (r == 100) safe->showInstructions (true);
                         else          safe->setFinish (r - 1, true);
                     });
}

void SoftSpokenEditor::setFinish (int f, bool remember)
{
    finish = jlimit (0, (int) ui::numFinishes - 1, f);
    proc.apvts.state.setProperty ("finish", finish, nullptr);
    if (remember) saveDefaultFinish (finish);
    lnf.setFinish (finish);
    brushed = ui::makePlate (finish, kBaseW * 2, kBaseH * 2);
    for (auto& s : swatches) s->setToggleState (s->finish == finish, dontSendNotification);
    sendLookAndFeelChange();   // slider text boxes pick up the new ink colour
    repaint();
    content.repaint();
}

void SoftSpokenEditor::paint (Graphics& g)
{
    g.fillAll (Colour (0xff0c0d0f));
}

void SoftSpokenEditor::resized()
{
    const float scale = jmin ((float) getWidth() / (float) kBaseW, (float) getHeight() / (float) kBaseH);
    const float ox = ((float) getWidth()  - kBaseW * scale) * 0.5f;
    const float oy = ((float) getHeight() - kBaseH * scale) * 0.5f;
    content.setBounds (0, 0, kBaseW, kBaseH);
    content.setTransform (AffineTransform::scale (scale).translated (ox, oy));
}

void SoftSpokenEditor::setListen (int mode)
{
    if (auto* prm = proc.apvts.getParameter (ids::listen))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 ((float) mode));
        prm->endChangeGesture();
    }
    timerCallback();
}

void SoftSpokenEditor::layoutContent()
{
    learnButton.setBounds (370, 24, 160, 40);
    screen.setBounds (40, 86, 820, 178);

    essPanel  = { 40, 280, 440, 248 };
    plosPanel = { 494, 280, 282, 248 };
    outPanel  = { 790, 280, 70, 248 };

    // Sibilance
    {
        auto head = essPanel.reduced (12, 10).removeFromTop (30);
        essListenButton.setBounds (head.removeFromRight (84));
        head.removeFromRight (6);
        essModeButton.setBounds (head.removeFromRight (78));
        head.removeFromRight (6);
        essOnButton.setBounds (head.removeFromRight (62));

        auto body = essPanel.reduced (12, 0).withTrimmedTop (48);
        essMeter.setBounds (body.removeFromBottom (44).withTrimmedBottom (12));
        const int kw = body.getWidth() / 3;
        for (auto* k : { &essThresh, &essRange, &essFreq })
            k->setBounds (body.removeFromLeft (kw).withSizeKeepingCentre (kw, 150));
    }
    // Plosives
    {
        auto head = plosPanel.reduced (12, 10).removeFromTop (30);
        plosListenButton.setBounds (head.removeFromRight (80));
        head.removeFromRight (6);
        plosOnButton.setBounds (head.removeFromRight (58));

        auto body = plosPanel.reduced (12, 0).withTrimmedTop (48);
        plosMeter.setBounds (body.removeFromBottom (44).withTrimmedBottom (12));
        const int kw = body.getWidth() / 2;
        for (auto* k : { &plosThresh, &plosCut })
            k->setBounds (body.removeFromLeft (kw).withSizeKeepingCentre (kw, 150));
    }
    output.setBounds (outPanel.withSizeKeepingCentre (70, 120).translated (0, 4));

    // footer
    for (int i = 0; i < ui::numFinishes; ++i)
        swatches[(size_t) i]->setBounds (96 + i * 23, 547, 21, 21);
    helpButton.setBounds (590, 541, 160, 32);

    help.setBounds (content.getLocalBounds());
}

void SoftSpokenEditor::paintPlate (Graphics& g)
{
    const auto& pal = ui::palette (finish);
    const auto plate = content.getLocalBounds().toFloat();

    g.drawImage (brushed, plate, RectanglePlacement::stretchToFit);

    if (pal.aged)
    {
        // Vintage: warm patina, darker worn edges and a few faint tarnish spots
        g.setGradientFill (ColourGradient (Colours::transparentBlack, plate.getCentreX(), plate.getCentreY(),
                                           Colour (0xff3a2410).withAlpha (0.38f), 0.0f, 0.0f, true));
        g.fillRect (plate);
        Random rnd (1957);
        for (int i = 0; i < 26; ++i)
        {
            const float rr = 6.0f + rnd.nextFloat() * 26.0f;
            const float x = rnd.nextFloat() * plate.getWidth(), y = rnd.nextFloat() * plate.getHeight();
            g.setColour (Colour (0xff5a3a18).withAlpha (0.025f + 0.03f * rnd.nextFloat()));
            g.fillEllipse (x - rr, y - rr * 0.7f, rr * 2.0f, rr * 1.4f);
        }
    }

    // bevelled edge
    g.setColour (Colours::white.withAlpha (0.45f));
    g.drawLine (1, 1, plate.getRight() - 1, 1, 2.0f);
    g.drawLine (1, 1, 1, plate.getBottom() - 1, 2.0f);
    g.setColour (Colours::black.withAlpha (0.45f));
    g.drawLine (1, plate.getBottom() - 1, plate.getRight() - 1, plate.getBottom() - 1, 2.0f);
    g.drawLine (plate.getRight() - 1, 1, plate.getRight() - 1, plate.getBottom() - 1, 2.0f);

    // screws
    const float sr = 8.0f;
    ui::drawScrew (g, { 20.0f, 20.0f }, sr, 0.35f);
    ui::drawScrew (g, { plate.getRight() - 20.0f, 20.0f }, sr, 1.1f);
    ui::drawScrew (g, { 20.0f, plate.getBottom() - 20.0f }, sr, 0.8f);
    ui::drawScrew (g, { plate.getRight() - 20.0f, plate.getBottom() - 20.0f }, sr, 0.15f);

    // title
    ui::drawEngraved (g, "SoftSpoken", { 44.0f, 18.0f, 300.0f, 38.0f },
                      Font (FontOptions (34.0f, Font::bold)).withExtraKerningFactor (0.02f), Justification::centredLeft, pal);
    ui::drawEngraved (g, "VOCAL DE-ESSER  /  DE-PLOSIVE", { 46.0f, 56.0f, 300.0f, 16.0f },
                      Font (FontOptions (10.5f, Font::bold)).withExtraKerningFactor (0.2f), Justification::centredLeft, pal);

    // brand
    {
        // [bear] Humble Bexar Audio: cream-outline bear on Gunmetal Blue and Polished Enamel Black
        const auto brandFont = Font (FontOptions (23.0f, Font::bold | Font::italic));
        const bool darkFinish = pal.name == "Gunmetal Blue" || pal.name == "Polished Enamel Black";
        const auto textArea = bexar::drawBearBeforeLabel (g, "Humble Bexar Audio", brandFont, { 560.0f, 20.0f, 300.0f, 30.0f },
                                                          Justification::centredRight, darkFinish);
        ui::drawEngraved (g, "Humble Bexar Audio", textArea, brandFont, Justification::centredRight, pal);
    }
    ui::drawEngraved (g, "MODEL SS-1", { 560.0f, 52.0f, 300.0f, 16.0f },
                      Font (FontOptions (10.5f, Font::bold)).withExtraKerningFactor (0.25f), Justification::centredRight, pal);

    // engraved section frames
    auto frame = [&] (Rectangle<int> r, const String& title)
    {
        auto f = r.toFloat();
        if (pal.enamel)
        {
            // printed outline on painted finishes
            g.setColour (pal.ink.withAlpha (0.28f));
            g.drawRoundedRectangle (f, 8.0f, 1.2f);
        }
        else
        {
            // engraved groove in the metal
            g.setColour (Colours::black.withAlpha (0.3f));
            g.drawRoundedRectangle (f, 8.0f, 1.2f);
            g.setColour (pal.engraveHi);
            g.drawRoundedRectangle (f.translated (0.8f, 1.0f), 8.0f, 1.0f);
        }
        if (title.isNotEmpty())
            ui::drawEngraved (g, title, r.reduced (14, 10).removeFromTop (30).toFloat(),
                              Font (FontOptions (15.0f, Font::bold)).withExtraKerningFactor (0.16f), Justification::centredLeft, pal);
    };
    frame (essPanel, "SIBILANCE");
    frame (plosPanel, "PLOSIVES");
    frame (outPanel, {});

    // footer legends
    const auto small = Font (FontOptions (10.5f, Font::bold)).withExtraKerningFactor (0.2f);
    ui::drawEngraved (g, "FINISH", { 44.0f, 549.0f, 60.0f, 16.0f }, small, Justification::centredLeft, pal);
    ui::drawEngraved (g, pal.name.toUpperCase(), { 286.0f, 549.0f, 220.0f, 16.0f }, small, Justification::centredLeft, pal);
    ui::drawEngraved (g, "VERSION 1.0", { 560.0f, 549.0f, 300.0f, 16.0f }, small, Justification::centredRight, pal);
}

void SoftSpokenEditor::timerCallback()
{
    const bool learning = proc.isLearning();
    pulse = std::fmod (pulse + 1.0f / 30.0f, 1.0f);
    learnButton.ledOverrideState = learning && pulse < 0.6f;   // blinks while listening
    learnButton.setButtonText (learning ? "STOP  " + String (proc.learnSeconds(), 0) + " s" : "LEARN");
    learnButton.repaint();

    String status;
    if (learning)
        status = "LEARNING...  " + String (proc.learnSibilants() * 5) + " ms of S sounds, "
               + String (proc.learnPops()) + (proc.learnPops() == 1 ? " pop" : " pops")
               + "  |  press STOP when done";
    else
    {
        status = proc.getLearnSummary();
        if (status.isEmpty()) status = "Press LEARN and play the vocal. SoftSpoken sets itself up from what it hears.";
    }
    screen.status = status;

    const int listen = (int) proc.apvts.getRawParameterValue (ids::listen)->load();
    essListenButton.setToggleState (listen == 1, dontSendNotification);
    plosListenButton.setToggleState (listen == 2, dontSendNotification);

    for (auto* k : { &essThresh, &essRange, &essFreq }) k->setEnabled (essOnButton.getToggleState());
    for (auto* k : { &plosThresh, &plosCut })          k->setEnabled (plosOnButton.getToggleState());

    essMeter.setValue (proc.core.meterSibGrDb.load());
    plosMeter.setValue (proc.core.meterPlosive.load());
    screen.repaint();
}
