#include "PluginEditor.h"

using namespace mateo;

namespace
{
    std::vector<float> evenly (int n)
    {
        std::vector<float> v;
        for (int i = 0; i < n; ++i)
            v.push_back (n > 1 ? (float) i / (float) (n - 1) : 0.5f);
        return v;
    }

    const std::vector<float> quarters { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f };

    // pozycje elementów w układzie bazowym 1400 x 470
    constexpr float kKnobX0 = 384.0f, kKnobY = 112.0f, kKnobStep = 102.0f;
    // kolumny przycisków: IRON | COMPRESSOR | POWER
    constexpr float kColX[]  = { 1100.0f, 1170.0f, 1262.0f };
    constexpr float kColW[]  = { 70.0f, 92.0f, 70.0f };
}

//==============================================================================
void MateoBusCompressorAudioProcessorEditor::InfoPanel::paint (juce::Graphics& g)
{
    using namespace juce;
    auto r = getLocalBounds().toFloat();
    const float k = r.getHeight() / 120.0f;
    auto area = r.reduced (10.0f * k, 7.0f * k);

    auto lines = StringArray::fromLines (text);

    // dobierz rozmiar czcionki tak, żeby cały opis się zmieścił
    TextLayout layout;
    for (float size = 12.2f; size >= 8.5f; size -= 0.4f)
    {
        AttributedString s;
        s.setWordWrap (AttributedString::byWord);
        s.setLineSpacing (1.0f * k);

        for (int i = 0; i < lines.size(); ++i)
        {
            const bool first = i == 0;
            const bool warn  = lines[i].startsWith ("UWAGA");
            const auto col = warn ? Colour (0xffffb347)
                                  : (lines[i].startsWith (PL ("Ustawienia")) ? Palette::pinkLight
                                                                             : (first ? Palette::textLight : Palette::textDim.brighter (0.25f)));
            s.append (lines[i] + (i < lines.size() - 1 ? "\n" : ""), mateoFont (size * k, first || warn), col);
        }

        layout.createLayout (s, area.getWidth());
        if (layout.getHeight() <= area.getHeight())
            break;
    }

    layout.draw (g, area);
}

//==============================================================================
MateoBusCompressorAudioProcessorEditor::MateoBusCompressorAudioProcessorEditor (MateoBusCompressorAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      blend     ("BLEND",     { "DRY", "WET" }, { 0.0f, 1.0f }, quarters),
      threshold ("THRESHOLD", { "-15", "0", "+15" }, { 0.0f, 0.5f, 1.0f }, quarters),
      ratio     ("RATIO",     { "1.5", "2", "4", "6", "8", "10" }, evenly (6), evenly (6)),
      attack    ("ATTACK - mS", { ".1", ".2", ".3", ".6", "1", "2", "3", "6", "10", "30" }, evenly (10), evenly (10)),
      release   ("RELEASE - S", { ".03", ".05", ".1", ".2", ".3", ".4", ".6", ".9", "1.2", "1.5", "Auto" }, evenly (11), evenly (11)),
      makeup    ("MAKE-UP",   { "0", "5", "10", "15", "+20" }, quarters, quarters),
      schpf     ("S-C",       { "OFF", "60", "80", "120", "200", "320" }, evenly (6), evenly (6))
{
    setLookAndFeel (&lnf);

    // ---- pokrętła -----------------------------------------------------------------
    struct KnobDef { KnobUnit* unit; const char* id; const char* tip; };
    const KnobDef knobs[] = {
        { &blend,     ID::blend,     "Kompresja równoległa: DRY = sygnał bez kompresji, WET = w pełni skompresowany." },
        { &threshold, ID::threshold, "Próg zadziałania. Kręć w lewo, aby kompresować mocniej." },
        { &ratio,     ID::ratio,     "Stopień kompresji: 1.5:1 (delikatnie) do 10:1 (prawie limiter)." },
        { &attack,    ID::attack,    "Czas ataku. Wolny atak (10-30 ms) przepuszcza transjenty = więcej uderzenia." },
        { &release,   ID::release,   "Czas powrotu. Auto dopasowuje się do muzyki (szybko po transjentach, wolno przy długiej kompresji)." },
        { &makeup,    ID::makeup,    "Wyrównanie głośności po kompresji (0 do +20 dB)." },
        { &schpf,     ID::hpf,       "Filtr górnoprzepustowy w detektorze: kompresor mniej reaguje na bas, mniej pompowania." },
    };

    for (auto& k : knobs)
    {
        addAndMakeVisible (*k.unit);
        k.unit->slider.setTooltip (PL (k.tip));
        sliderAttachments.push_back (std::make_unique<SliderAttachment> (proc.apvts, k.id, k.unit->slider));
        k.unit->repaint();
    }

    // ---- przełączniki i przyciski -------------------------------------------------------
    struct BtnDef { juce::Button* b; const char* id; const char* tip; };
    const BtnDef buttons[] = {
        { &link,   ID::link,   "LINK ON: wspólny detektor L/R, stabilny obraz stereo. OFF: każdy kanał kompresowany osobno." },
        { &slam,   ID::slam,   "SLAM: mocniej wpycha sygnał w VCA i nasyca - agresywne, głośne brzmienie." },
        { &iron,   ID::iron,   "IRON: transformatory wyjściowe - nasycenie dołu, ciepło, lekko zaokrąglona góra." },
        { &compIn, ID::compIn, "COMPRESSOR: włącza/wyłącza samą kompresję (porównanie z oryginałem)." },
        { &power,  ID::power,  "POWER: włącza/wyłącza całą wtyczkę (bypass)." },
    };

    for (auto& b : buttons)
    {
        addAndMakeVisible (*b.b);
        b.b->setTooltip (PL (b.tip));
        buttonAttachments.push_back (std::make_unique<ButtonAttachment> (proc.apvts, b.id, *b.b));
    }

    addAndMakeVisible (grMeter);
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);

    // ---- presety ------------------------------------------------------------------------
    for (auto* b : { &prevButton, &nextButton, &saveButton, &loadButton, &abButton })
        addAndMakeVisible (*b);

    prevButton.setTooltip (PL ("Poprzedni preset"));
    nextButton.setTooltip (PL ("Następny preset"));
    saveButton.setTooltip (PL ("Zapisz bieżące ustawienia jako preset użytkownika"));
    loadButton.setTooltip (PL ("Wczytaj preset z pliku"));
    abButton  .setTooltip (PL ("A/B: przełącz między dwiema wersjami ustawień"));

    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (+1); };
    saveButton.onClick = [this] { savePreset(); };
    loadButton.onClick = [this] { loadPresetFile(); };
    abButton  .onClick = [this] { toggleAB(); };

    addAndMakeVisible (presetBox);
    presetBox.setJustificationType (juce::Justification::centred);
    presetBox.onChange = [this] { onPresetChosen(); };
    refreshPresetList();

    // ---- AI -------------------------------------------------------------------------------
    aiTarget.addItemList (AIAssistant::targetNames(), 1);
    aiIntensity.addItemList (AIAssistant::intensityNames(), 1);
    aiTarget.setSelectedItemIndex ((int) proc.apvts.state.getProperty ("aiTarget", 0), juce::dontSendNotification);
    aiIntensity.setSelectedItemIndex ((int) proc.apvts.state.getProperty ("aiIntensity", 1), juce::dontSendNotification);
    aiTarget.onChange    = [this] { proc.apvts.state.setProperty ("aiTarget",    aiTarget.getSelectedItemIndex(),    nullptr); };
    aiIntensity.onChange = [this] { proc.apvts.state.setProperty ("aiIntensity", aiIntensity.getSelectedItemIndex(), nullptr); };
    aiTarget.setTooltip (PL ("Na czym jest kompresor - AI dobierze charakter ustawień do tego celu."));
    aiIntensity.setTooltip (PL ("Jak mocno kompresować: Light / Medium / Heavy."));

    addAndMakeVisible (aiTarget);
    addAndMakeVisible (aiIntensity);
    addAndMakeVisible (aiButton);
    addAndMakeVisible (undoButton);
    addAndMakeVisible (initButton);
    addAndMakeVisible (aiInfo);

    aiButton.setTooltip (PL ("Odtwórz utwór i kliknij: AI posłucha 6 s sygnału i ustawi kompresor. Kliknij ponownie, aby przerwać."));
    undoButton.setTooltip (PL ("Cofnij ustawienia sprzed AI"));
    initButton.setTooltip (PL ("Ustawienia domyślne"));

    aiButton.onClick   = [this] { startOrStopAI(); };
    undoButton.onClick = [this] { undoAI(); };
    initButton.onClick = [this] { proc.presets.loadFactory (0); refreshPresetList(); };
    undoButton.setEnabled (false);

    aiInfo.setText (PL ("AI PRESET ASSIST\n"
                        "1. Wybierz cel (np. Lead Vocal, Mix Bus) i intensywność.\n"
                        "2. Odtwórz fragment utworu i kliknij AI LISTEN.\n"
                        "3. AI posłucha 6 s sygnału (poziom, szczyty, transjenty, ilość dołu, szerokość stereo) "
                        "i ustawi wszystkie pokrętła. Działa lokalnie, bez internetu. UNDO przywraca poprzednie ustawienia."));

    // ---- rozmiar ----------------------------------------------------------------------------
    renderBackground();

    setResizable (true, true);
    setResizeLimits (840, 282, 1820, 611);
    getConstrainer()->setFixedAspectRatio ((double) baseWidth / (double) baseHeight);

    const int savedWidth = (int) proc.apvts.state.getProperty ("uiWidth", 1190);
    const int w = juce::jlimit (840, 1820, savedWidth);
    setSize (w, juce::roundToInt ((float) w * (float) baseHeight / (float) baseWidth));

    startTimerHz (30);
}

MateoBusCompressorAudioProcessorEditor::~MateoBusCompressorAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

//==============================================================================
void MateoBusCompressorAudioProcessorEditor::renderBackground()
{
    using namespace juce;
    constexpr float k = 2.0f;   // obraz renderowany w 2x dla ostrości
    background = Image (Image::ARGB, (int) (baseWidth * k), (int) (baseHeight * k), true);
    Graphics g (background);
    g.addTransform (AffineTransform::scale (k));

    const float W = (float) baseWidth, H = (float) baseHeight;
    Random rng (20261212);

    // ---- drewniane boki ------------------------------------------------------------------
    auto drawWood = [&] (Rectangle<float> r)
    {
        ColourGradient wood (Colour (0xff7a4526), r.getX(), 0.0f, Colour (0xff4e2a15), r.getRight(), 0.0f, false);
        wood.addColour (0.5, Colour (0xff935a33));
        g.setGradientFill (wood);
        g.fillRect (r);

        for (int i = 0; i < 46; ++i)
        {
            const float x0 = r.getX() + rng.nextFloat() * r.getWidth();
            const float amp = 0.6f + rng.nextFloat() * 2.2f;
            const float freq = 0.008f + rng.nextFloat() * 0.02f;
            const float ph = rng.nextFloat() * 6.28f;
            Path p;
            for (float y = 0.0f; y <= H; y += 6.0f)
            {
                const float x = jlimit (r.getX(), r.getRight(), x0 + amp * std::sin (y * freq + ph));
                if (y == 0.0f) p.startNewSubPath (x, y); else p.lineTo (x, y);
            }
            const bool dark = rng.nextBool();
            g.setColour ((dark ? Colour (0xff2c1508) : Colour (0xffc58a5a)).withAlpha (0.10f + rng.nextFloat() * 0.18f));
            g.strokePath (p, PathStrokeType (0.5f + rng.nextFloat() * 1.2f));
        }

        g.setColour (Colours::black.withAlpha (0.35f));
        g.drawRect (r, 1.0f);
        ColourGradient sheen (Colours::white.withAlpha (0.10f), r.getX(), 0.0f, Colours::transparentWhite, r.getCentreX(), 0.0f, false);
        g.setGradientFill (sheen);
        g.fillRect (r);
    };
    drawWood ({ 0.0f, 0.0f, 22.0f, H });
    drawWood ({ W - 22.0f, 0.0f, 22.0f, H });

    // ---- nagłówek ------------------------------------------------------------------------------
    const Rectangle<float> header (22.0f, 0.0f, W - 44.0f, 64.0f);
    {
        ColourGradient hg (Colour (0xff2c2529), 0.0f, 0.0f, Colour (0xff141113), 0.0f, 64.0f, false);
        g.setGradientFill (hg);
        g.fillRect (header);

        ColourGradient glow (Palette::pinkGlow.withAlpha (0.20f), 64.0f, 32.0f, Palette::pinkGlow.withAlpha (0.0f), 360.0f, 32.0f, true);
        g.setGradientFill (glow);
        g.fillRect (header);

        g.setColour (Palette::pinkGlow.withAlpha (0.8f));
        g.fillRect (22.0f, 62.0f, W - 44.0f, 2.0f);

        drawMLogo (g, { 36.0f, 6.0f, 52.0f, 52.0f });

        g.setColour (Colours::white);
        g.setFont (mateoFont (31.0f, true));
        g.drawText ("Mateo", Rectangle<float> (100.0f, 4.0f, 200.0f, 36.0f), Justification::centredLeft, false);

        g.setColour (Palette::pinkLight);
        g.setFont (mateoFont (12.5f, true).withExtraKerningFactor (0.32f));
        g.drawText ("BUS COMPRESSOR", Rectangle<float> (102.0f, 38.0f, 260.0f, 18.0f), Justification::centredLeft, false);

        g.setColour (Palette::textDim);
        g.setFont (mateoFont (11.0f, true).withExtraKerningFactor (0.15f));
        g.drawText ("PRESET", Rectangle<float> (560.0f, 22.0f, 70.0f, 20.0f), Justification::centredRight, false);
        g.setFont (mateoFont (11.0f));
        g.drawText ("STEREO VCA  v1.0", Rectangle<float> (1236.0f, 22.0f, 134.0f, 20.0f), Justification::centredRight, false);
    }

    // ---- różowa płyta czołowa ----------------------------------------------------------------------
    const Rectangle<float> face (22.0f, 64.0f, W - 44.0f, 262.0f);
    {
        ColourGradient fg (Palette::pinkLight, 0.0f, face.getY(), Palette::pinkDeep, 0.0f, face.getBottom(), false);
        fg.addColour (0.45, Palette::pink);
        g.setGradientFill (fg);
        g.fillRect (face);

        // szczotkowanie
        for (int i = 0; i < 2600; ++i)
        {
            const float y = face.getY() + rng.nextFloat() * face.getHeight();
            const float x = face.getX() + rng.nextFloat() * face.getWidth();
            const float len = 30.0f + rng.nextFloat() * 260.0f;
            g.setColour ((rng.nextBool() ? Colours::white : Colour (0xff6a0f3a)).withAlpha (0.025f + rng.nextFloat() * 0.05f));
            g.drawLine (x, y, jmin (face.getRight(), x + len), y, 0.6f);
        }

        // połysk
        ColourGradient sheen (Colours::white.withAlpha (0.16f), 0.0f, face.getY(), Colours::white.withAlpha (0.0f), 0.0f, face.getY() + 90.0f, false);
        g.setGradientFill (sheen);
        g.fillRect (face.withHeight (90.0f));

        g.setColour (Colours::white.withAlpha (0.45f));
        g.drawLine (face.getX(), face.getY() + 2.5f, face.getRight(), face.getY() + 2.5f, 1.0f);
        g.setColour (Colours::black.withAlpha (0.35f));
        g.drawLine (face.getX(), face.getBottom() - 1.0f, face.getRight(), face.getBottom() - 1.0f, 2.0f);

        // otwory rack
        auto rackHole = [&] (float cx, float cy)
        {
            auto r = Rectangle<float> (26.0f, 13.0f).withCentre ({ cx, cy });
            g.setColour (Colours::white.withAlpha (0.35f));
            g.fillRoundedRectangle (r.translated (0.0f, 1.0f), 6.5f);
            g.setColour (Colour (0xff1a0a12));
            g.fillRoundedRectangle (r, 6.5f);
            g.setColour (Colours::black.withAlpha (0.6f));
            g.drawRoundedRectangle (r, 6.5f, 1.0f);
        };
        rackHole (49.0f, 90.0f);  rackHole (49.0f, 300.0f);
        rackHole (W - 49.0f, 90.0f);  rackHole (W - 49.0f, 300.0f);

        drawScrew (g, { 49.0f, 196.0f }, 6.0f, 0.4f);
        drawScrew (g, { W - 49.0f, 196.0f }, 6.0f, 1.1f);

        // linie oddzielające (jak w analogu)
        g.setColour (Palette::ink.withAlpha (0.75f));
        g.fillRect (kColX[1] - 0.6f, 112.0f, 1.2f, 180.0f);
        g.fillRect (kColX[2] - 0.6f, 112.0f, 1.2f, 180.0f);

        // tytuły przycisków
        g.setFont (mateoFont (13.0f, true));
        const char* titles[] = { "IRON", "COMPRESSOR", "POWER" };
        for (int i = 0; i < 3; ++i)
            g.drawText (titles[i], Rectangle<float> (kColX[i], 118.0f, kColW[i], 18.0f), Justification::centred, false);

        // grawer pod pokrętłami
        g.setColour (Palette::ink.withAlpha (0.55f));
        g.setFont (mateoFont (10.5f, true).withExtraKerningFactor (0.35f));
        g.drawText ("STEREO  VCA  BUS  COMPRESSOR", Rectangle<float> (kKnobX0, 290.0f, 7.0f * kKnobStep, 16.0f), Justification::centred, false);

        // znaczek "M" na płycie
        drawMLogo (g, { 1300.0f, 268.0f, 30.0f, 30.0f });
    }

    // ---- pasek AI -----------------------------------------------------------------------------------
    const Rectangle<float> ai (22.0f, 326.0f, W - 44.0f, H - 326.0f);
    {
        ColourGradient ag (Colour (0xff221c20), 0.0f, ai.getY(), Colour (0xff0f0c0e), 0.0f, ai.getBottom(), false);
        g.setGradientFill (ag);
        g.fillRect (ai);

        ColourGradient glow (Palette::pinkGlow.withAlpha (0.14f), 200.0f, 400.0f, Palette::pinkGlow.withAlpha (0.0f), 560.0f, 400.0f, true);
        g.setGradientFill (glow);
        g.fillRect (ai);

        g.setColour (Palette::pinkGlow.withAlpha (0.5f));
        g.fillRect (22.0f, ai.getY(), W - 44.0f, 1.5f);

        // tytuł z iskrą
        Path spark;
        const Point<float> sc (52.0f, 349.0f);
        const float sr = 8.0f;
        spark.startNewSubPath (sc.x, sc.y - sr);
        spark.quadraticTo (sc.x + sr * 0.16f, sc.y - sr * 0.16f, sc.x + sr, sc.y);
        spark.quadraticTo (sc.x + sr * 0.16f, sc.y + sr * 0.16f, sc.x, sc.y + sr);
        spark.quadraticTo (sc.x - sr * 0.16f, sc.y + sr * 0.16f, sc.x - sr, sc.y);
        spark.quadraticTo (sc.x - sr * 0.16f, sc.y - sr * 0.16f, sc.x, sc.y - sr);
        spark.closeSubPath();
        g.setColour (Palette::pinkGlow);
        g.fillPath (spark);

        g.setFont (mateoFont (14.0f, true).withExtraKerningFactor (0.18f));
        g.drawText ("AI PRESET ASSIST", Rectangle<float> (66.0f, 339.0f, 300.0f, 20.0f), Justification::centredLeft, false);

        g.setColour (Palette::textDim);
        g.setFont (mateoFont (10.5f, true).withExtraKerningFactor (0.15f));
        g.drawText ("TARGET",    Rectangle<float> (44.0f, 363.0f, 150.0f, 14.0f), Justification::centredLeft, false);
        g.drawText ("INTENSITY", Rectangle<float> (252.0f, 363.0f, 150.0f, 14.0f), Justification::centredLeft, false);
        g.drawText ("LEVELS",    Rectangle<float> (1160.0f, 338.0f, 160.0f, 14.0f), Justification::centred, false);

        // wnęka na opis AI
        auto inset = Rectangle<float> (600.0f, 338.0f, 530.0f, 120.0f);
        g.setColour (Colours::white.withAlpha (0.05f));
        g.fillRoundedRectangle (inset.translated (0.0f, 1.0f), 6.0f);
        g.setColour (Colour (0xff0a0809));
        g.fillRoundedRectangle (inset, 6.0f);
        g.setColour (Palette::pinkDeep.withAlpha (0.5f));
        g.drawRoundedRectangle (inset, 6.0f, 1.0f);
    }
}

void MateoBusCompressorAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (background, getLocalBounds().toFloat());
}

void MateoBusCompressorAudioProcessorEditor::layoutAt (juce::Component& c, float x, float y, float w, float h)
{
    c.setBounds (juce::Rectangle<float> (x * scale, y * scale, w * scale, h * scale).toNearestInt());
}

void MateoBusCompressorAudioProcessorEditor::resized()
{
    scale = (float) getWidth() / (float) baseWidth;
    proc.apvts.state.setProperty ("uiWidth", getWidth(), nullptr);

    // panel główny
    layoutAt (grMeter, 84.0f, 98.0f, 220.0f, 200.0f);
    layoutAt (link, 314.0f, 104.0f, 60.0f, 90.0f);
    layoutAt (slam, 314.0f, 202.0f, 60.0f, 90.0f);

    KnobUnit* units[] = { &blend, &threshold, &ratio, &attack, &release, &makeup, &schpf };
    for (int i = 0; i < 7; ++i)
        layoutAt (*units[i], kKnobX0 + (float) i * kKnobStep, kKnobY, KnobUnit::baseWidth, KnobUnit::baseHeight);

    juce::Button* btns[] = { &iron, &compIn, &power };
    for (int i = 0; i < 3; ++i)
        layoutAt (*btns[i], kColX[i] + kColW[i] * 0.5f - 38.0f, 160.0f, 76.0f, 76.0f);

    // nagłówek
    layoutAt (prevButton, 636.0f, 17.0f, 30.0f, 30.0f);
    layoutAt (presetBox,  670.0f, 17.0f, 310.0f, 30.0f);
    layoutAt (nextButton, 984.0f, 17.0f, 30.0f, 30.0f);
    layoutAt (saveButton, 1026.0f, 17.0f, 62.0f, 30.0f);
    layoutAt (loadButton, 1094.0f, 17.0f, 62.0f, 30.0f);
    layoutAt (abButton,   1162.0f, 17.0f, 52.0f, 30.0f);

    // AI
    layoutAt (aiTarget,    44.0f,  378.0f, 196.0f, 30.0f);
    layoutAt (aiIntensity, 252.0f, 378.0f, 136.0f, 30.0f);
    layoutAt (aiButton,    402.0f, 370.0f, 182.0f, 42.0f);
    layoutAt (undoButton,  402.0f, 422.0f, 86.0f,  28.0f);
    layoutAt (initButton,  498.0f, 422.0f, 86.0f,  28.0f);
    layoutAt (aiInfo,      600.0f, 338.0f, 530.0f, 120.0f);

    layoutAt (inMeter,  1166.0f, 354.0f, 70.0f, 108.0f);
    layoutAt (outMeter, 1246.0f, 354.0f, 70.0f, 108.0f);
}

//==============================================================================
void MateoBusCompressorAudioProcessorEditor::timerCallback()
{
    grMeter.setGainReduction (proc.meterGR.load());
    inMeter.pushLevels  (proc.meterIn[0].exchange (0.0f),  proc.meterIn[1].exchange (0.0f));
    outMeter.pushLevels (proc.meterOut[0].exchange (0.0f), proc.meterOut[1].exchange (0.0f));

    const bool running = proc.analyzer.isRunning() || proc.isAIThinking();
    if (running || wasRunning)
        aiButton.setProgress (proc.analyzer.getProgress(), running, proc.isAIThinking());
    wasRunning = running;

    // analiza skończona -> AI liczy ustawienia w tle
    if (proc.analyzer.hasResult())
    {
        proc.launchAISuggestion (proc.analyzer.takeResult(), aiTarget.getSelectedItemIndex(), aiIntensity.getSelectedItemIndex());
        aiInfo.setText (PL ("AI dobiera ustawienia...\nSymuluję kompresor na nagranym fragmencie i szukam progu, "
                            "który da docelową redukcję."));
    }

    AIAssistant::Suggestion sug;
    if (proc.takeAISuggestion (sug))
        handleAIResult (sug);
}

//==============================================================================
void MateoBusCompressorAudioProcessorEditor::refreshPresetList()
{
    presetBox.clear (juce::dontSendNotification);

    juce::String lastCategory;
    for (int i = 0; i < proc.presets.getNumFactory(); ++i)
    {
        const auto& fp = proc.presets.getFactory (i);
        if (fp.category != lastCategory)
        {
            presetBox.addSectionHeading (fp.category);
            lastCategory = fp.category;
        }
        presetBox.addItem (fp.name, 1 + i);
    }

    const auto user = proc.presets.getUserPresets();
    if (! user.isEmpty())
    {
        presetBox.addSectionHeading ("User");
        for (int i = 0; i < user.size(); ++i)
            presetBox.addItem (user[i].getFileNameWithoutExtension(), userPresetBaseId + i);
    }

    if (hasAiPreset)
    {
        presetBox.addSectionHeading ("AI");
        presetBox.addItem (aiLastName, aiPresetId);
    }

    // zaznacz bieżący
    const auto current = proc.presets.getCurrentName();
    for (int i = 0; i < presetBox.getNumItems(); ++i)
    {
        if (presetBox.getItemText (i) == current)
        {
            presetBox.setSelectedItemIndex (i, juce::dontSendNotification);
            return;
        }
    }
    presetBox.setText (current, juce::dontSendNotification);
}

void MateoBusCompressorAudioProcessorEditor::onPresetChosen()
{
    const int id = presetBox.getSelectedId();
    if (id <= 0)
        return;

    if (id == aiPresetId && hasAiPreset)
    {
        proc.presets.apply (aiLastSettings);
        proc.presets.setCurrentName (aiLastName);
    }
    else if (id >= userPresetBaseId)
    {
        const auto user = proc.presets.getUserPresets();
        const int idx = id - userPresetBaseId;
        if (juce::isPositiveAndBelow (idx, user.size()))
            proc.presets.loadUser (user[idx]);
    }
    else
    {
        proc.presets.loadFactory (id - 1);
    }
}

void MateoBusCompressorAudioProcessorEditor::stepPreset (int delta)
{
    const int n = presetBox.getNumItems();
    if (n == 0)
        return;

    int idx = presetBox.getSelectedItemIndex();
    if (idx < 0)
        idx = delta > 0 ? -1 : 0;

    idx = (idx + delta + n) % n;
    presetBox.setSelectedItemIndex (idx, juce::sendNotificationSync);
}

void MateoBusCompressorAudioProcessorEditor::savePreset()
{
    auto folder = PresetManager::getUserFolder();
    folder.createDirectory();

    chooser = std::make_unique<juce::FileChooser> (PL ("Zapisz preset Mateo Bus Compressor"),
                                                   folder.getChildFile ("My Preset" + juce::String (PresetManager::fileExtension)),
                                                   juce::String ("*") + PresetManager::fileExtension);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this] (const juce::FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (f == juce::File())
                                  return;
                              proc.presets.saveUser (f.withFileExtension (PresetManager::fileExtension));
                              refreshPresetList();
                          });
}

void MateoBusCompressorAudioProcessorEditor::loadPresetFile()
{
    auto folder = PresetManager::getUserFolder();
    chooser = std::make_unique<juce::FileChooser> (PL ("Wczytaj preset"), folder, juce::String ("*") + PresetManager::fileExtension);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (f.existsAsFile() && proc.presets.loadUser (f))
                                  refreshPresetList();
                          });
}

void MateoBusCompressorAudioProcessorEditor::toggleAB()
{
    const auto current = proc.presets.capture();
    if (! abInitialised)
    {
        abSlot = current;
        abInitialised = true;
    }

    proc.presets.apply (abSlot);
    abSlot = current;

    abButton.setToggleState (! abButton.getToggleState(), juce::dontSendNotification);
    abButton.setButtonText (abButton.getToggleState() ? "B" : "A/B");
}

//==============================================================================
void MateoBusCompressorAudioProcessorEditor::startOrStopAI()
{
    if (proc.isAIThinking())
        return;

    if (proc.analyzer.isRunning())
    {
        proc.analyzer.cancel();
        aiInfo.setText (PL ("Analiza przerwana."));
        return;
    }

    proc.analyzer.start();
    aiButton.setProgress (0.0f, true, false);
    aiInfo.setText (PL ("AI słucha...\nOdtwórz utwór - liczy się tylko fragment z sygnałem (cisza jest pomijana). "
                        "Potrzeba ok. 6 s muzyki. Cel: ") + aiTarget.getText() + " / " + aiIntensity.getText() + ".");
}

void MateoBusCompressorAudioProcessorEditor::handleAIResult (const AIAssistant::Suggestion& sug)
{
    undoSettings = proc.presets.capture();
    undoName = proc.presets.getCurrentName();
    hasUndo = true;
    undoButton.setEnabled (true);

    proc.presets.apply (sug.settings);
    proc.presets.setCurrentName (sug.name);

    aiLastSettings = sug.settings;
    aiLastName = sug.name;
    hasAiPreset = true;

    aiInfo.setText (sug.explanation);
    aiButton.setProgress (1.0f, false, false);
    refreshPresetList();
}

void MateoBusCompressorAudioProcessorEditor::undoAI()
{
    if (! hasUndo)
        return;

    proc.presets.apply (undoSettings);
    proc.presets.setCurrentName (undoName);
    hasUndo = false;
    undoButton.setEnabled (false);
    aiInfo.setText (PL ("Przywrócono ustawienia sprzed AI."));
    refreshPresetList();
}
