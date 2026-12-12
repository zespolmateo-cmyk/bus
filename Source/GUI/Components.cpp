#include "Components.h"

namespace mateo
{
    using namespace juce;

    static Path sparklePath (Point<float> c, float r)
    {
        Path p;
        p.startNewSubPath (c.x, c.y - r);
        p.quadraticTo (c.x + r * 0.16f, c.y - r * 0.16f, c.x + r, c.y);
        p.quadraticTo (c.x + r * 0.16f, c.y + r * 0.16f, c.x, c.y + r);
        p.quadraticTo (c.x - r * 0.16f, c.y + r * 0.16f, c.x - r, c.y);
        p.quadraticTo (c.x - r * 0.16f, c.y - r * 0.16f, c.x, c.y - r);
        p.closeSubPath();
        return p;
    }

    //==============================================================================
    KnobUnit::KnobUnit (const String& t, StringArray scaleLabels, std::vector<float> lp, std::vector<float> dp)
        : title (t), labels (std::move (scaleLabels)), labelPos (std::move (lp)), dotPos (std::move (dp))
    {
        slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
        slider.setMouseDragSensitivity (220);
        slider.setVelocityBasedMode (false);
        slider.onValueChange = [this] { repaint(); };
        addAndMakeVisible (slider);
    }

    void KnobUnit::resized()
    {
        const float k = u();
        const auto c = knobCentre();
        const float side = (knobRadius + 6.0f) * 2.0f * k;
        slider.setBounds (Rectangle<float> (side, side).withCentre (c).toNearestInt());
    }

    void KnobUnit::paint (Graphics& g)
    {
        const float k = u();
        const auto c = knobCentre();
        const float start = MathConstants<float>::pi * 1.25f;
        const float end   = MathConstants<float>::pi * 2.75f;

        // tytuł
        g.setColour (Palette::ink);
        g.setFont (mateoFont (14.0f * k, true).withExtraKerningFactor (0.04f));
        g.drawText (title, Rectangle<float> (0.0f, 4.0f * k, (float) getWidth(), 20.0f * k), Justification::centred, false);

        // kropki skali
        g.setColour (Palette::ink.withAlpha (0.85f));
        for (auto pos : dotPos)
        {
            const float a = start + pos * (end - start);
            const Point<float> p (c.x + std::sin (a) * (knobRadius + 6.5f) * k, c.y - std::cos (a) * (knobRadius + 6.5f) * k);
            const float r = 1.7f * k;
            g.fillEllipse (p.x - r, p.y - r, 2.0f * r, 2.0f * r);
        }

        // opisy skali
        g.setFont (mateoFont (10.5f * k, true));
        for (int i = 0; i < labels.size() && i < (int) labelPos.size(); ++i)
        {
            const float a = start + labelPos[(size_t) i] * (end - start);
            const float rr = (knobRadius + 15.0f) * k;
            const Point<float> p (c.x + std::sin (a) * rr, c.y - std::cos (a) * rr);
            g.drawText (labels[i], Rectangle<float> (34.0f * k, 12.0f * k).withCentre (p), Justification::centred, false);
        }

        // okienko wartości
        auto chip = Rectangle<float> (68.0f * k, 18.0f * k).withCentre ({ getWidth() * 0.5f, 145.0f * k });
        g.setColour (Colours::white.withAlpha (0.25f));
        g.fillRoundedRectangle (chip.translated (0.0f, 1.0f * k), 4.0f * k);
        ColourGradient bg (Colour (0xff22191e), 0.0f, chip.getY(), Colour (0xff0e0a0c), 0.0f, chip.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (chip, 4.0f * k);
        g.setColour (Colours::black.withAlpha (0.6f));
        g.drawRoundedRectangle (chip, 4.0f * k, 1.0f);

        g.setColour (Palette::pinkGlow);
        g.setFont (mateoFont (11.5f * k, true));
        g.drawText (slider.getTextFromValue (slider.getValue()), chip, Justification::centred, false);
    }

    //==============================================================================
    LeverSwitch::LeverSwitch (const String& plate) : Button (plate)
    {
        setClickingTogglesState (true);
    }

    void LeverSwitch::paintButton (Graphics& g, bool over, bool)
    {
        const float k = (float) getWidth() / 60.0f;
        const bool on = getToggleState();

        // tabliczka
        auto plate = Rectangle<float> (8.0f * k, 2.0f * k, 44.0f * k, 17.0f * k);
        g.setColour (Colours::black.withAlpha (0.3f));
        g.fillRoundedRectangle (plate.translated (0.0f, 1.0f * k), 2.0f * k);
        g.setColour (Colour (0xff1a1417));
        g.fillRoundedRectangle (plate, 2.0f * k);
        g.setColour (Colours::white.withAlpha (0.92f));
        g.setFont (mateoFont (11.5f * k, true).withExtraKerningFactor (0.06f));
        g.drawText (getName(), plate, Justification::centred, false);

        // ON / OFF
        g.setColour (Palette::ink);
        g.setFont (mateoFont (9.5f * k, true));
        g.drawText ("ON",  Rectangle<float> (40.0f * k, 26.0f * k, 20.0f * k, 12.0f * k), Justification::centred, false);
        g.drawText ("OFF", Rectangle<float> (39.0f * k, 70.0f * k, 22.0f * k, 12.0f * k), Justification::centred, false);

        // nakrętka
        const Point<float> c (26.0f * k, 54.0f * k);
        const float nr = 11.0f * k;
        Path hex;
        for (int i = 0; i < 6; ++i)
        {
            const float a = MathConstants<float>::pi / 6.0f + (float) i * MathConstants<float>::pi / 3.0f;
            const Point<float> p (c.x + std::cos (a) * nr, c.y + std::sin (a) * nr);
            if (i == 0) hex.startNewSubPath (p); else hex.lineTo (p);
        }
        hex.closeSubPath();

        g.setColour (Colours::black.withAlpha (0.35f));
        g.fillPath (hex, AffineTransform::translation (1.0f * k, 2.0f * k));
        ColourGradient nut (Colour (0xfff2f2f4), c.x - nr, c.y - nr, Colour (0xff6c6d72), c.x + nr, c.y + nr, false);
        g.setGradientFill (nut);
        g.fillPath (hex);
        g.setColour (Colours::black.withAlpha (0.45f));
        g.strokePath (hex, PathStrokeType (0.8f * k));

        const float ir = 6.5f * k;
        ColourGradient ring (Colour (0xff4b4c50), c.x, c.y - ir, Colour (0xffd8d8dc), c.x, c.y + ir, false);
        g.setGradientFill (ring);
        g.fillEllipse (c.x - ir, c.y - ir, 2.0f * ir, 2.0f * ir);

        // dźwignia
        const float len = 27.0f * k;
        const float dirY = on ? -1.0f : 1.0f;
        const Point<float> tip (c.x, c.y + dirY * len);

        Path lever;
        lever.startNewSubPath (c.x - 3.6f * k, c.y);
        lever.lineTo (tip.x - 2.3f * k, tip.y);
        lever.lineTo (tip.x + 2.3f * k, tip.y);
        lever.lineTo (c.x + 3.6f * k, c.y);
        lever.closeSubPath();

        g.setColour (Colours::black.withAlpha (0.3f));
        g.fillPath (lever, AffineTransform::translation (3.0f * k, 3.0f * k));
        g.fillEllipse (tip.x - 4.6f * k + 3.0f * k, tip.y - 4.6f * k + 3.0f * k, 9.2f * k, 9.2f * k);

        ColourGradient metal (Colour (0xff8a8b90), c.x - 4.0f * k, 0.0f, Colour (0xff8a8b90), c.x + 4.0f * k, 0.0f, false);
        metal.addColour (0.45, Colour (0xfffafafc));
        g.setGradientFill (metal);
        g.fillPath (lever);

        ColourGradient ball (Colour (0xffffffff), tip.x - 2.0f * k, tip.y - 2.5f * k, Colour (0xff77787d), tip.x + 4.0f * k, tip.y + 4.0f * k, true);
        g.setGradientFill (ball);
        g.fillEllipse (tip.x - 4.6f * k, tip.y - 4.6f * k, 9.2f * k, 9.2f * k);
        g.setColour (Colours::black.withAlpha (0.35f));
        g.drawEllipse (tip.x - 4.6f * k, tip.y - 4.6f * k, 9.2f * k, 9.2f * k, 0.6f * k);

        if (over)
        {
            g.setColour (Palette::pinkGlow.withAlpha (0.18f));
            g.fillEllipse (c.x - 16.0f * k, c.y - 16.0f * k, 32.0f * k, 32.0f * k);
        }
    }

    //==============================================================================
    IllumButton::IllumButton (const String& name, const String& capText, bool isPower)
        : Button (name), cap (capText), power (isPower)
    {
        setClickingTogglesState (true);
    }

    void IllumButton::paintButton (Graphics& g, bool over, bool down)
    {
        const float k = (float) getWidth() / 76.0f;
        const bool on = getToggleState();
        const auto c = getLocalBounds().toFloat().getCentre();
        auto bezel = Rectangle<float> (56.0f * k, 56.0f * k).withCentre (c);

        if (on)
        {
            const Colour glowCol = power ? Palette::pinkGlow : Colour (0xffffe6f2);
            for (int i = 6; i >= 1; --i)
            {
                g.setColour (glowCol.withAlpha (0.045f * (float) (7 - i)));
                g.fillRoundedRectangle (bezel.expanded ((float) i * 1.6f * k), (7.0f + (float) i) * k);
            }
        }

        g.setColour (Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (bezel.translated (1.0f * k, 2.5f * k), 6.0f * k);

        ColourGradient bz (Colour (0xff7a6c63), bezel.getX(), bezel.getY(), Colour (0xff3b322d), bezel.getRight(), bezel.getBottom(), false);
        g.setGradientFill (bz);
        g.fillRoundedRectangle (bezel, 6.0f * k);
        g.setColour (Colours::black.withAlpha (0.55f));
        g.drawRoundedRectangle (bezel, 6.0f * k, 1.0f * k);

        auto capR = bezel.reduced (7.0f * k);
        if (down) capR = capR.reduced (1.0f * k);

        g.setColour (Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (capR.expanded (1.5f * k), 4.0f * k);

        if (on)
        {
            ColourGradient lit (power ? Colour (0xffffd9ea) : Colour (0xfffffcf6), capR.getCentreX(), capR.getCentreY(),
                                power ? Colour (0xffff7fb8) : Colour (0xffffd3e6), capR.getRight(), capR.getBottom(), true);
            g.setGradientFill (lit);
        }
        else
        {
            ColourGradient off (Colour (0xffeae5dd), capR.getX(), capR.getY(), Colour (0xffbfb8ad), capR.getRight(), capR.getBottom(), false);
            g.setGradientFill (off);
        }
        g.fillRoundedRectangle (capR, 4.0f * k);

        g.setColour (Colours::white.withAlpha (on ? 0.7f : 0.45f));
        g.drawLine (capR.getX() + 4.0f * k, capR.getY() + 1.2f * k, capR.getRight() - 4.0f * k, capR.getY() + 1.2f * k, 1.0f * k);

        if (over)
        {
            g.setColour (Palette::pinkGlow.withAlpha (0.25f));
            g.drawRoundedRectangle (bezel.expanded (1.5f * k), 7.0f * k, 1.2f * k);
        }

        g.setColour (on ? (power ? Colour (0xffa0104f) : Colour (0xff8a2a55)) : Colour (0xff6d6266));
        g.setFont (mateoFont (11.0f * k, true));
        g.drawText (cap, capR, Justification::centred, false);
    }

    //==============================================================================
    void GRMeter::setGainReduction (float db)
    {
        db = jlimit (0.0f, 22.0f, db);
        const float coeff = db > needle ? 0.45f : 0.16f;   // balistyka wskazówki
        needle += coeff * (db - needle);
        readout += 0.25f * (db - readout);
        repaint();
    }

    void GRMeter::paint (Graphics& g)
    {
        const float k = (float) getWidth() / 220.0f;
        auto box = getLocalBounds().toFloat();

        // obudowa miernika
        g.setColour (Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (box.translated (2.0f * k, 3.0f * k).reduced (1.0f), 6.0f * k);
        ColourGradient bg (Colour (0xff222124), 0.0f, 0.0f, Colour (0xff060606), 0.0f, box.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (box.reduced (1.0f), 6.0f * k);
        g.setColour (Colours::white.withAlpha (0.12f));
        g.drawRoundedRectangle (box.reduced (1.5f), 6.0f * k, 1.0f);

        // tarcza z podświetleniem
        auto face = Rectangle<float> (12.0f * k, 12.0f * k, 196.0f * k, 122.0f * k);
        {
            ColourGradient lit (Colour (0xfffff6e2), face.getCentreX(), face.getBottom() + 10.0f * k,
                                Colour (0xffe1c697), face.getX(), face.getY(), true);
            g.setGradientFill (lit);
            g.fillRect (face);

            ColourGradient pinkTint (Palette::pinkGlow.withAlpha (0.10f), face.getCentreX(), face.getBottom(),
                                     Palette::pinkGlow.withAlpha (0.0f), face.getCentreX(), face.getY(), false);
            g.setGradientFill (pinkTint);
            g.fillRect (face);
        }

        {
            Graphics::ScopedSaveState save (g);
            g.reduceClipRegion (face.toNearestInt());

            const Point<float> pivot (face.getCentreX(), face.getY() + 158.0f * k);
            const float rScale = 118.0f * k;
            const float maxA = degreesToRadians (40.0f);
            auto angleFor = [maxA] (float db) { return -maxA + jlimit (0.0f, 1.04f, db / 20.0f) * 2.0f * maxA; };
            auto at = [pivot] (float a, float r) { return Point<float> (pivot.x + std::sin (a) * r, pivot.y - std::cos (a) * r); };

            // łuk
            Path arc;
            arc.addCentredArc (pivot.x, pivot.y, rScale, rScale, 0.0f, -maxA, maxA, true);
            g.setColour (Colour (0xff1c1416));
            g.strokePath (arc, PathStrokeType (1.4f * k));

            Path arc2;
            arc2.addCentredArc (pivot.x, pivot.y, rScale - 4.0f * k, rScale - 4.0f * k, 0.0f, angleFor (12.0f), maxA, true);
            g.setColour (Palette::pinkDeep);
            g.strokePath (arc2, PathStrokeType (3.0f * k));

            g.setFont (mateoFont (12.0f * k, true));
            for (int v = 0; v <= 20; ++v)
            {
                const float a = angleFor ((float) v);
                const bool major = (v % 4) == 0;
                g.setColour (Colour (0xff1c1416));
                g.drawLine ({ at (a, rScale), at (a, rScale + (major ? 10.0f : 5.0f) * k) }, (major ? 1.6f : 1.0f) * k);
                if (major)
                    g.drawText (String (v), Rectangle<float> (24.0f * k, 14.0f * k).withCentre (at (a, rScale + 19.0f * k)),
                                Justification::centred, false);
            }

            g.setColour (Colour (0xff1c1416));
            g.setFont (mateoFont (13.0f * k, true));
            g.drawText ("dB", Rectangle<float> (60.0f * k, 16.0f * k).withCentre ({ face.getCentreX(), face.getY() + 76.0f * k }), Justification::centred, false);
            g.setFont (mateoFont (9.5f * k, true).withExtraKerningFactor (0.12f));
            g.drawText ("COMPRESSION", Rectangle<float> (120.0f * k, 12.0f * k).withCentre ({ face.getCentreX(), face.getY() + 92.0f * k }), Justification::centred, false);
            g.setColour (Palette::pinkDeep);
            g.setFont (mateoFont (8.5f * k, true).withExtraKerningFactor (0.2f));
            g.drawText ("MATEO", Rectangle<float> (80.0f * k, 10.0f * k).withCentre ({ face.getCentreX(), face.getY() + 108.0f * k }), Justification::centred, false);

            // wskazówka
            const float a = angleFor (needle);
            const auto tip  = at (a, rScale + 8.0f * k);
            const auto base = at (a, 40.0f * k);
            g.setColour (Colours::black.withAlpha (0.22f));
            g.drawLine ({ base.translated (2.5f * k, 3.0f * k), tip.translated (2.5f * k, 3.0f * k) }, 1.8f * k);
            g.setColour (Colour (0xff141012));
            g.drawLine ({ base, tip }, 1.6f * k);
            g.setColour (Palette::pinkGlow);
            g.drawLine ({ at (a, rScale - 14.0f * k), tip }, 1.8f * k);

            // szkło
            ColourGradient glass (Colours::white.withAlpha (0.28f), 0.0f, face.getY(), Colours::white.withAlpha (0.0f), 0.0f, face.getY() + face.getHeight() * 0.55f, false);
            g.setGradientFill (glass);
            g.fillRect (face.withHeight (face.getHeight() * 0.55f));
        }

        // wewnętrzny cień tarczy
        g.setColour (Colours::black.withAlpha (0.55f));
        g.drawRect (face, 1.5f * k);

        // dolna płyta: śruba zera + odczyt cyfrowy
        drawScrew (g, { 42.0f * k, 164.0f * k }, 7.0f * k, 0.6f);

        auto readoutBox = Rectangle<float> (74.0f * k, 147.0f * k, 128.0f * k, 34.0f * k);
        g.setColour (Colour (0xff030203));
        g.fillRoundedRectangle (readoutBox, 4.0f * k);
        g.setColour (Colours::white.withAlpha (0.08f));
        g.drawRoundedRectangle (readoutBox, 4.0f * k, 1.0f);

        g.setColour (Palette::textDim);
        g.setFont (mateoFont (9.0f * k, true));
        g.drawText ("GR", readoutBox.withWidth (28.0f * k).translated (4.0f * k, 0.0f), Justification::centred, false);

        const String txt = (readout > 0.05f ? "-" : "") + String (readout, 1) + " dB";
        auto txtArea = readoutBox.withTrimmedLeft (30.0f * k).withTrimmedRight (8.0f * k);
        g.setFont (mateoFont (19.0f * k, true));
        g.setColour (Palette::pinkGlow.withAlpha (0.35f));
        g.drawText (txt, txtArea.translated (0.0f, 0.5f * k).expanded (1.0f * k), Justification::centredRight, false);
        g.setColour (Colour (0xffff7ab8));
        g.drawText (txt, txtArea, Justification::centredRight, false);
    }

    //==============================================================================
    LevelMeter::LevelMeter (const String& l) : label (l) {}

    void LevelMeter::pushLevels (float linL, float linR)
    {
        const float in[2] = { linL, linR };
        for (int ch = 0; ch < 2; ++ch)
        {
            const float db = in[ch] > 0.001f ? jmax (-60.0f, 20.0f * std::log10 (in[ch])) : -60.0f;
            level[ch] = jmax (db, level[ch] - 1.3f);
            if (db >= hold[ch]) { hold[ch] = db; holdTicks[ch] = 40; }
            else if (--holdTicks[ch] <= 0) hold[ch] = jmax (-60.0f, hold[ch] - 1.0f);
        }
        repaint();
    }

    void LevelMeter::paint (Graphics& g)
    {
        const float k = (float) getWidth() / 70.0f;
        const int segments = 24;
        const float top = 4.0f * k, bottom = (float) getHeight() - 30.0f * k;
        const float segH = (bottom - top) / (float) segments;

        auto segColour = [] (int i, bool lit)
        {
            Colour c = i >= 22 ? Colour (0xffff3b4a) : (i >= 18 ? Colour (0xffffd1e6) : Colour (0xffff5fa8));
            return lit ? c : c.withAlpha (0.10f);
        };

        for (int ch = 0; ch < 2; ++ch)
        {
            const float x = (14.0f + (float) ch * 24.0f) * k;
            const float w = 18.0f * k;

            g.setColour (Colour (0xff070506));
            g.fillRoundedRectangle (x - 2.0f * k, top - 2.0f * k, w + 4.0f * k, bottom - top + 4.0f * k, 3.0f * k);

            for (int i = 0; i < segments; ++i)
            {
                const float segDb = -48.0f + (float) i * 2.0f;     // -48 .. -2 dBFS (ostatni = 0)
                const bool lit = level[ch] >= segDb;
                const bool isHold = hold[ch] >= segDb && hold[ch] < segDb + 2.0f && hold[ch] > -48.0f;
                const float y = bottom - (float) (i + 1) * segH;
                g.setColour (segColour (i, lit || isHold));
                g.fillRoundedRectangle (x, y + 0.8f * k, w, segH - 1.6f * k, 1.2f * k);
            }
        }

        g.setColour (Palette::textLight);
        g.setFont (mateoFont (11.0f * k, true).withExtraKerningFactor (0.1f));
        g.drawText (label, Rectangle<float> (0.0f, bottom + 4.0f * k, (float) getWidth(), 13.0f * k), Justification::centred, false);

        const float pk = jmax (hold[0], hold[1]);
        g.setColour (pk > -0.5f ? Colour (0xffff3b4a) : Palette::pinkLight);
        g.setFont (mateoFont (10.0f * k, true));
        g.drawText (pk <= -59.9f ? String ("-inf") : String (pk, 1),
                    Rectangle<float> (0.0f, bottom + 16.0f * k, (float) getWidth(), 12.0f * k), Justification::centred, false);
    }

    //==============================================================================
    AIButton::AIButton() : Button ("AI LISTEN") {}

    void AIButton::setProgress (float p, bool isRunning, bool isThinking)
    {
        progress = p;
        running = isRunning;
        thinking = isThinking;
        pulse += 0.12f;
        repaint();
    }

    void AIButton::paintButton (Graphics& g, bool over, bool down)
    {
        auto r = getLocalBounds().toFloat().reduced (2.0f);
        const float corner = r.getHeight() * 0.5f;
        const float k = r.getHeight() / 34.0f;

        if (running)
        {
            const float glow = 0.5f + 0.5f * std::sin (pulse);
            for (int i = 4; i >= 1; --i)
            {
                g.setColour (Palette::pinkGlow.withAlpha (0.06f * glow * (float) (5 - i)));
                g.fillRoundedRectangle (r.expanded ((float) i * 1.5f), corner + (float) i);
            }

            g.setColour (Colour (0xff140e12));
            g.fillRoundedRectangle (r, corner);

            Graphics::ScopedSaveState s (g);
            Path clip; clip.addRoundedRectangle (r, corner);
            g.reduceClipRegion (clip);
            ColourGradient fill (Palette::pinkDeep, r.getX(), 0.0f, Palette::pinkGlow, r.getX() + r.getWidth() * progress, 0.0f, false);
            g.setGradientFill (fill);
            g.fillRect (r.withWidth (r.getWidth() * jlimit (0.0f, 1.0f, progress)));
        }
        else
        {
            Colour top = Palette::pinkLight, bot = Palette::pinkDeep;
            if (over) { top = top.brighter (0.1f); bot = bot.brighter (0.1f); }
            if (down) std::swap (top, bot);
            g.setColour (Colours::black.withAlpha (0.4f));
            g.fillRoundedRectangle (r.translated (0.0f, 2.0f), corner);
            ColourGradient grad (top, 0.0f, r.getY(), bot, 0.0f, r.getBottom(), false);
            g.setGradientFill (grad);
            g.fillRoundedRectangle (r, corner);
            g.setColour (Colours::white.withAlpha (0.35f));
            g.drawLine (r.getX() + corner, r.getY() + 1.5f, r.getRight() - corner, r.getY() + 1.5f, 1.0f);
        }

        g.setColour (running ? Palette::pinkGlow : Colours::white.withAlpha (0.6f));
        g.drawRoundedRectangle (r, corner, 1.2f);

        // ikona i tekst
        const Point<float> ic (r.getX() + corner + 4.0f * k, r.getCentreY());
        g.setColour (Colours::white);
        g.fillPath (sparklePath (ic, 8.0f * k));
        g.fillPath (sparklePath (ic.translated (8.0f * k, -7.0f * k), 3.5f * k));

        const String caption = thinking ? String ("AI THINKING...")
                             : running  ? ("LISTENING  " + String (roundToInt (progress * 100.0f)) + "%")
                                        : String ("AI LISTEN");
        g.setFont (mateoFont (14.0f * k, true).withExtraKerningFactor (0.06f));
        g.drawText (caption, r.withTrimmedLeft (corner + 16.0f * k), Justification::centred, false);
    }
}
