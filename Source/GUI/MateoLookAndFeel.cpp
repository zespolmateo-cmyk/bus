#include "MateoLookAndFeel.h"

namespace mateo
{
    using namespace juce;

    Font mateoFont (float height, bool bold)
    {
        return Font (FontOptions (height, bold ? Font::bold : Font::plain));
    }

    static Point<float> dirFromAngle (float a)  { return { std::sin (a), -std::cos (a) }; }

    // metal szczotkowany "kątowo" - jasność zależna od kąta, jak odbicie światła
    static void fillAngularMetal (Graphics& g, Point<float> c, float r, float base, float amp)
    {
        constexpr int segments = 96;
        const float step = MathConstants<float>::twoPi / (float) segments;

        for (int i = 0; i < segments; ++i)
        {
            const float a = (float) i * step;
            const float mid = a + step * 0.5f;
            float b = base + amp * (0.60f * std::cos (2.0f * (mid - 0.65f))
                                  + 0.22f * std::cos (6.0f * mid + 1.1f)
                                  + 0.18f * std::cos (4.0f * (mid + 0.3f)));
            b = jlimit (0.0f, 1.0f, b);

            Path wedge;
            wedge.addPieSegment (c.x - r, c.y - r, 2.0f * r, 2.0f * r, a, a + step + 0.012f, 0.0f);
            g.setColour (Colour::fromFloatRGBA (b, b, jmin (1.0f, b * 1.015f + 0.005f), 1.0f));
            g.fillPath (wedge);
        }
    }

    void drawSilverKnob (Graphics& g, Point<float> c, float R, float angle, bool highlighted)
    {
        // cień
        for (int i = 0; i < 7; ++i)
        {
            const float k = 1.0f + (float) i * 0.045f;
            g.setColour (Colours::black.withAlpha (0.085f));
            g.fillEllipse (c.x - R * k + R * 0.07f, c.y - R * k + R * 0.20f, 2.0f * R * k, 2.0f * R * k);
        }

        if (highlighted)
        {
            g.setColour (Palette::pinkGlow.withAlpha (0.25f));
            g.drawEllipse (c.x - R * 1.07f, c.y - R * 1.07f, R * 2.14f, R * 2.14f, R * 0.06f);
        }

        // spódnica z radełkowaniem
        fillAngularMetal (g, c, R, 0.62f, 0.30f);

        constexpr int teeth = 60;
        for (int i = 0; i < teeth; ++i)
        {
            const float a = (float) i * MathConstants<float>::twoPi / (float) teeth;
            const auto d = dirFromAngle (a);
            g.setColour ((i % 2) ? Colours::black.withAlpha (0.28f) : Colours::white.withAlpha (0.30f));
            g.drawLine ({ c + d * (R * 0.86f), c + d * (R * 0.985f) }, jmax (0.6f, R * 0.035f));
        }

        g.setColour (Colours::black.withAlpha (0.55f));
        g.drawEllipse (c.x - R, c.y - R, 2.0f * R, 2.0f * R, jmax (0.8f, R * 0.03f));

        // korpus (fazowanie)
        const float rBody = R * 0.80f;
        {
            ColourGradient bevel (Colour (0xfff8f8fa), c.x - rBody * 0.6f, c.y - rBody * 0.8f,
                                  Colour (0xff5d5f64), c.x + rBody * 0.6f, c.y + rBody * 0.9f, false);
            g.setGradientFill (bevel);
            g.fillEllipse (c.x - rBody, c.y - rBody, 2.0f * rBody, 2.0f * rBody);
        }

        // nakrętka - szczotkowane aluminium
        const float rCap = R * 0.71f;
        fillAngularMetal (g, c, rCap, 0.80f, 0.17f);

        for (int i = 1; i < 14; ++i)
        {
            const float rr = rCap * (float) i / 14.0f;
            g.setColour ((i % 2) ? Colours::white.withAlpha (0.06f) : Colours::black.withAlpha (0.045f));
            g.drawEllipse (c.x - rr, c.y - rr, 2.0f * rr, 2.0f * rr, jmax (0.5f, R * 0.012f));
        }

        {
            ColourGradient spec (Colours::white.withAlpha (0.55f), c.x - rCap * 0.35f, c.y - rCap * 0.60f,
                                 Colours::white.withAlpha (0.0f), c.x - rCap * 0.10f, c.y + rCap * 0.25f, true);
            g.setGradientFill (spec);
            g.fillEllipse (c.x - rCap, c.y - rCap, 2.0f * rCap, 2.0f * rCap);
        }

        g.setColour (Colours::black.withAlpha (0.35f));
        g.drawEllipse (c.x - rCap, c.y - rCap, 2.0f * rCap, 2.0f * rCap, jmax (0.6f, R * 0.022f));
        g.setColour (Colours::white.withAlpha (0.45f));
        g.drawEllipse (c.x - rBody, c.y - rBody, 2.0f * rBody, 2.0f * rBody, jmax (0.5f, R * 0.015f));

        // wskaźnik (grawerowana linia + różowy punkt)
        const auto d = dirFromAngle (angle);
        const Point<float> perp (-d.y, d.x);
        const auto p1 = c + d * (rCap * 0.16f);
        const auto p2 = c + d * (rCap * 0.93f);
        g.setColour (Colours::white.withAlpha (0.45f));
        g.drawLine ({ p1 + perp * (R * 0.045f), p2 + perp * (R * 0.045f) }, R * 0.05f);
        g.setColour (Colour (0xff1c191b));
        g.drawLine ({ p1, p2 }, R * 0.085f);

        const auto dot = c + d * (R * 0.92f);
        const float dr = R * 0.07f;
        g.setColour (Palette::pinkGlow.withAlpha (0.35f));
        g.fillEllipse (dot.x - dr * 1.8f, dot.y - dr * 1.8f, dr * 3.6f, dr * 3.6f);
        g.setColour (Palette::pinkGlow);
        g.fillEllipse (dot.x - dr, dot.y - dr, dr * 2.0f, dr * 2.0f);
    }

    void drawMLogo (Graphics& g, Rectangle<float> area)
    {
        auto r = area.withSizeKeepingCentre (jmin (area.getWidth(), area.getHeight()),
                                             jmin (area.getWidth(), area.getHeight()));
        const auto c = r.getCentre();
        const float R = r.getWidth() * 0.5f;

        g.setColour (Colours::black.withAlpha (0.4f));
        g.fillEllipse (r.translated (0.0f, R * 0.08f));

        // srebrny pierścień
        fillAngularMetal (g, c, R, 0.70f, 0.25f);
        g.setColour (Colours::black.withAlpha (0.5f));
        g.drawEllipse (r.reduced (0.5f), jmax (0.8f, R * 0.04f));

        // środek
        auto inner = r.reduced (R * 0.16f);
        ColourGradient bg (Colour (0xff3a1428), c.x, c.y - R * 0.6f, Colour (0xff120910), c.x, c.y + R * 0.8f, false);
        g.setGradientFill (bg);
        g.fillEllipse (inner);

        ColourGradient glow (Palette::pinkGlow.withAlpha (0.55f), c.x, c.y,
                             Palette::pinkGlow.withAlpha (0.0f), c.x + R * 0.85f, c.y, true);
        g.setGradientFill (glow);
        g.fillEllipse (inner);

        g.setColour (Palette::pinkLight.withAlpha (0.7f));
        g.drawEllipse (inner, jmax (0.6f, R * 0.03f));

        // litera M
        g.setFont (mateoFont (R * 1.12f, true));
        g.setColour (Colours::black.withAlpha (0.5f));
        g.drawText ("M", inner.translated (0.0f, R * 0.05f), Justification::centred, false);
        g.setColour (Colours::white);
        g.drawText ("M", inner, Justification::centred, false);
        g.setColour (Palette::pinkLight.withAlpha (0.35f));
        g.drawText ("M", inner.translated (0.0f, -R * 0.02f), Justification::centred, false);

        // odblask szkła
        ColourGradient gloss (Colours::white.withAlpha (0.25f), c.x, c.y - R, Colours::white.withAlpha (0.0f), c.x, c.y, false);
        g.setGradientFill (gloss);
        g.fillEllipse (inner.withHeight (inner.getHeight() * 0.55f));
    }

    void drawScrew (Graphics& g, Point<float> c, float r, float angle)
    {
        g.setColour (Colours::black.withAlpha (0.35f));
        g.fillEllipse (c.x - r + 0.6f, c.y - r + 1.0f, 2.0f * r, 2.0f * r);
        ColourGradient grad (Colour (0xffeeeeee), c.x - r * 0.5f, c.y - r * 0.7f, Colour (0xff6f6f73), c.x + r * 0.6f, c.y + r, true);
        g.setGradientFill (grad);
        g.fillEllipse (c.x - r, c.y - r, 2.0f * r, 2.0f * r);
        g.setColour (Colours::black.withAlpha (0.5f));
        g.drawEllipse (c.x - r, c.y - r, 2.0f * r, 2.0f * r, 0.7f);

        const auto d = dirFromAngle (angle);
        const Point<float> p (-d.y, d.x);
        g.setColour (Colour (0xff3a3a3e));
        g.drawLine ({ c - d * (r * 0.65f), c + d * (r * 0.65f) }, r * 0.28f);
        g.drawLine ({ c - p * (r * 0.65f), c + p * (r * 0.65f) }, r * 0.28f);
    }

    //==============================================================================
    MateoLookAndFeel::MateoLookAndFeel()
    {
        setColour (PopupMenu::backgroundColourId,            Palette::graphite);
        setColour (PopupMenu::textColourId,                  Palette::textLight);
        setColour (PopupMenu::headerTextColourId,            Palette::pinkLight);
        setColour (PopupMenu::highlightedBackgroundColourId, Palette::pinkDeep);
        setColour (PopupMenu::highlightedTextColourId,       Colours::white);

        setColour (ComboBox::textColourId,       Palette::textLight);
        setColour (ComboBox::backgroundColourId, Colour (0xff120e11));
        setColour (ComboBox::outlineColourId,    Palette::pinkDeep);
        setColour (ComboBox::arrowColourId,      Palette::pinkLight);

        setColour (TextButton::buttonColourId,   Colour (0xff221c20));
        setColour (TextButton::buttonOnColourId, Palette::pinkDeep);
        setColour (TextButton::textColourOffId,  Palette::textLight);
        setColour (TextButton::textColourOnId,   Colours::white);

        setColour (Label::textColourId, Palette::textLight);
        setColour (BubbleComponent::backgroundColourId, Palette::graphite);
        setColour (BubbleComponent::outlineColourId,    Palette::pinkDeep);
        setColour (TooltipWindow::textColourId, Palette::textLight);
    }

    void MateoLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                             float start, float end, Slider& s)
    {
        const auto area = Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
        const float R = jmin (area.getWidth(), area.getHeight()) * 0.5f * 0.86f;
        drawSilverKnob (g, area.getCentre(), R, start + pos * (end - start), s.isMouseOverOrDragging());
    }

    void MateoLookAndFeel::drawComboBox (Graphics& g, int width, int height, bool, int, int, int, int, ComboBox& box)
    {
        auto r = Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
        const float corner = (float) height * 0.25f;

        ColourGradient bg (Colour (0xff1d171b), 0.0f, 0.0f, Colour (0xff0d0a0c), 0.0f, (float) height, false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (r, corner);

        g.setColour (box.isMouseOver (true) ? Palette::pinkGlow : Palette::pinkDeep.withAlpha (0.8f));
        g.drawRoundedRectangle (r, corner, 1.2f);

        // strzałka
        const float aw = (float) height * 0.28f;
        const float ax = (float) width - (float) height * 0.55f;
        const float ay = (float) height * 0.5f;
        Path arrow;
        arrow.addTriangle (ax - aw * 0.5f, ay - aw * 0.25f, ax + aw * 0.5f, ay - aw * 0.25f, ax, ay + aw * 0.35f);
        g.setColour (Palette::pinkLight);
        g.fillPath (arrow);
    }

    Font MateoLookAndFeel::getComboBoxFont (ComboBox& box)
    {
        return mateoFont (jmin (15.0f, (float) box.getHeight() * 0.52f), true);
    }

    void MateoLookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
    {
        label.setBounds (8, 1, box.getWidth() - box.getHeight() - 8, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    Font MateoLookAndFeel::getPopupMenuFont()
    {
        return mateoFont (15.0f);
    }

    void MateoLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const float corner = r.getHeight() * 0.3f;
        const bool on = b.getToggleState();

        Colour top = on ? Palette::pink : Colour (0xff2b2428);
        Colour bot = on ? Palette::pinkDeep : Colour (0xff141013);
        if (over) { top = top.brighter (0.12f); bot = bot.brighter (0.12f); }
        if (down) std::swap (top, bot);

        ColourGradient grad (top, 0.0f, r.getY(), bot, 0.0f, r.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (r, corner);

        g.setColour (Colours::white.withAlpha (0.10f));
        g.drawLine (r.getX() + corner, r.getY() + 1.0f, r.getRight() - corner, r.getY() + 1.0f, 1.0f);
        g.setColour (over ? Palette::pinkGlow : Palette::pinkDeep.withAlpha (0.7f));
        g.drawRoundedRectangle (r, corner, 1.0f);
    }

    Font MateoLookAndFeel::getTextButtonFont (TextButton&, int buttonHeight)
    {
        return mateoFont (jmin (14.0f, (float) buttonHeight * 0.48f), true);
    }

    void MateoLookAndFeel::drawBubble (Graphics& g, BubbleComponent&, const Point<float>&, const Rectangle<float>& body)
    {
        g.setColour (Colours::black.withAlpha (0.4f));
        g.fillRoundedRectangle (body.translated (0.0f, 2.0f), 5.0f);
        g.setColour (Palette::graphite);
        g.fillRoundedRectangle (body, 5.0f);
        g.setColour (Palette::pinkGlow);
        g.drawRoundedRectangle (body.reduced (0.5f), 5.0f, 1.2f);
    }

    Font MateoLookAndFeel::getSliderPopupFont (Slider&)       { return mateoFont (14.0f, true); }
    int  MateoLookAndFeel::getSliderPopupPlacement (Slider&)  { return BubbleComponent::above; }

    void MateoLookAndFeel::drawTooltip (Graphics& g, const String& text, int width, int height)
    {
        auto r = Rectangle<float> (0.0f, 0.0f, (float) width, (float) height);
        g.setColour (Palette::graphite);
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (Palette::pinkDeep);
        g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);

        AttributedString s;
        s.setJustification (Justification::centredLeft);
        s.append (text, mateoFont (13.5f), Palette::textLight);
        TextLayout layout;
        layout.createLayoutWithBalancedLineLengths (s, (float) width - 16.0f);
        layout.draw (g, r.reduced (8.0f, 5.0f));
    }

    Rectangle<int> MateoLookAndFeel::getTooltipBounds (const String& tipText, Point<int> screenPos, Rectangle<int> parentArea)
    {
        AttributedString s;
        s.append (tipText, mateoFont (13.5f), Palette::textLight);
        TextLayout layout;
        layout.createLayoutWithBalancedLineLengths (s, 320.0f);

        const int w = (int) (layout.getWidth() + 20.0f);
        const int h = (int) (layout.getHeight() + 12.0f);
        return Rectangle<int> (screenPos.x > parentArea.getCentreX() ? screenPos.x - (w + 12) : screenPos.x + 24,
                               screenPos.y > parentArea.getCentreY() ? screenPos.y - (h + 6) : screenPos.y + 6,
                               w, h).constrainedWithin (parentArea);
    }
}
