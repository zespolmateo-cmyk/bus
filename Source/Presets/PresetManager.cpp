#include "PresetManager.h"

namespace mateo
{
    PresetManager::PresetManager (juce::AudioProcessorValueTreeState& state) : apvts (state)
    {
        using S = CompSettings;
        constexpr int A = kReleaseAutoIndex;

        auto add = [this] (const char* cat, const char* name, CompSettings s)
        {
            factory.add ({ PL (name), PL (cat), s });
        };

        //                                         blend   thr    mk  ratio att rel hpf  link   slam   iron
        add ("Basic",       "Default",               S::make (100,   0.0f, 0.0f, 2, 8, A, 0));

        add ("Mix Bus",     "Mix Glue 2:1",          S::make (100,  -2.0f, 2.0f, 1, 8, A, 1));
        add ("Mix Bus",     "Mix Gentle 1.5:1",      S::make (100,  -3.0f, 1.5f, 0, 9, A, 1));
        add ("Mix Bus",     "Mix Punch 4:1",         S::make (100,   1.0f, 2.5f, 2, 9, 4, 2));
        add ("Mix Bus",     "Mix Classic 4:1 Auto",  S::make (100,   2.0f, 3.0f, 2, 8, A, 0));
        add ("Mix Bus",     "Loud Mix Iron",         S::make (100,  -1.0f, 4.0f, 2, 7, A, 2, true, false, true));

        add ("Drums",       "Drum Bus Punch",        S::make (100,  -4.0f, 4.0f, 2, 8, 3, 2, true, false, true));
        add ("Drums",       "Drum Smash Parallel",   S::make ( 45, -12.0f, 8.0f, 5, 0, 2, 1, true, true,  true));
        add ("Drums",       "Drum Room Pump",        S::make ( 60, -10.0f, 6.0f, 5, 2, 5, 3, true, true,  false));
        add ("Drums",       "Snappy Kit",            S::make (100,  -5.0f, 3.0f, 3, 9, 2, 2, true, false, true));

        add ("Vocals",      "Lead Vocal Smooth",     S::make (100,  -4.0f, 3.0f, 2, 6, A, 3));
        add ("Vocals",      "Lead Vocal Upfront",    S::make (100,  -7.0f, 5.0f, 3, 5, A, 3, true, false, true));
        add ("Vocals",      "Vocal Bus Glue",        S::make (100,  -3.0f, 2.0f, 1, 7, A, 3));
        add ("Vocals",      "Backing Vocals Tight",  S::make (100,  -6.0f, 4.0f, 2, 4, 5, 4));
        add ("Vocals",      "Backing Vocals Wide",   S::make (100,  -5.0f, 3.0f, 2, 5, A, 4, false));
        add ("Vocals",      "Rap Vocal Forward",     S::make ( 85,  -8.0f, 5.0f, 3, 3, 4, 3, true, false, true));

        add ("Instruments", "Bass Bus Control",      S::make (100,  -5.0f, 3.0f, 2, 7, 5, 0, true, false, true));
        add ("Instruments", "Guitar Bus Glue",       S::make (100,  -3.0f, 2.0f, 1, 8, A, 2));
        add ("Instruments", "Keys & Pads Gentle",    S::make (100,  -2.0f, 1.5f, 0, 9, A, 1));
        add ("Instruments", "Piano Glue",            S::make (100,  -3.0f, 2.0f, 1, 7, 6, 1));

        add ("Mastering",   "Master Transparent",    S::make (100,   0.0f, 1.0f, 0, 9, A, 1));
        add ("Mastering",   "Master Glue + Iron",    S::make (100,  -1.0f, 1.5f, 1, 9, A, 1, true, false, true));
        add ("Mastering",   "Master Loud",           S::make (100,  -3.0f, 3.0f, 1, 8, A, 2, true, true,  true));

        add ("Creative",    "Pumping Slam",          S::make (100, -12.0f, 6.0f, 5, 1, 5, 0, true, true,  true));
        add ("Creative",    "Parallel NY Style",     S::make ( 50, -14.0f,10.0f, 5, 2, 3, 1, true, true,  false));
        add ("Creative",    "Lo-Fi Crush",           S::make ( 70, -15.0f,12.0f, 5, 0, 0, 5, true, true,  true));
    }

    juce::File PresetManager::getUserFolder()
    {
        return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                   .getChildFile ("Mateo")
                   .getChildFile ("Mateo Bus Compressor")
                   .getChildFile ("Presets");
    }

    juce::Array<juce::File> PresetManager::getUserPresets() const
    {
        juce::Array<juce::File> files;
        auto folder = getUserFolder();
        if (folder.isDirectory())
            files = folder.findChildFiles (juce::File::findFiles, false, juce::String ("*") + fileExtension);

        struct ByName { static int compareElements (const juce::File& a, const juce::File& b)
                        { return a.getFileName().compareNatural (b.getFileName()); } };
        ByName sorter;
        files.sort (sorter);
        return files;
    }

    void PresetManager::setParam (const char* id, float value)
    {
        if (auto* p = apvts.getParameter (id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (value));
            p->endChangeGesture();
        }
    }

    CompSettings PresetManager::capture() const
    {
        auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
        CompSettings s;
        s.blend     = v (ID::blend);
        s.threshold = v (ID::threshold);
        s.makeup    = v (ID::makeup);
        s.ratio     = juce::roundToInt (v (ID::ratio));
        s.attack    = juce::roundToInt (v (ID::attack));
        s.release   = juce::roundToInt (v (ID::release));
        s.hpf       = juce::roundToInt (v (ID::hpf));
        s.link      = v (ID::link)   > 0.5f;
        s.slam      = v (ID::slam)   > 0.5f;
        s.iron      = v (ID::iron)   > 0.5f;
        s.compIn    = v (ID::compIn) > 0.5f;
        return s;
    }

    void PresetManager::apply (const CompSettings& s)
    {
        setParam (ID::blend,     s.blend);
        setParam (ID::threshold, s.threshold);
        setParam (ID::makeup,    s.makeup);
        setParam (ID::ratio,     (float) s.ratio);
        setParam (ID::attack,    (float) s.attack);
        setParam (ID::release,   (float) s.release);
        setParam (ID::hpf,       (float) s.hpf);
        setParam (ID::link,      s.link   ? 1.0f : 0.0f);
        setParam (ID::slam,      s.slam   ? 1.0f : 0.0f);
        setParam (ID::iron,      s.iron   ? 1.0f : 0.0f);
        setParam (ID::compIn,    s.compIn ? 1.0f : 0.0f);
    }

    void PresetManager::loadFactory (int index)
    {
        if (! juce::isPositiveAndBelow (index, factory.size()))
            return;

        apply (factory.getReference (index).settings);
        setCurrentName (factory.getReference (index).name);
    }

    bool PresetManager::loadUser (const juce::File& file)
    {
        auto xml = juce::XmlDocument::parse (file);
        if (xml == nullptr || ! xml->hasTagName ("MateoBusCompressorPreset"))
            return false;

        CompSettings s = capture();
        s.blend     = (float) xml->getDoubleAttribute (ID::blend,     s.blend);
        s.threshold = (float) xml->getDoubleAttribute (ID::threshold, s.threshold);
        s.makeup    = (float) xml->getDoubleAttribute (ID::makeup,    s.makeup);
        s.ratio     = xml->getIntAttribute  (ID::ratio,   s.ratio);
        s.attack    = xml->getIntAttribute  (ID::attack,  s.attack);
        s.release   = xml->getIntAttribute  (ID::release, s.release);
        s.hpf       = xml->getIntAttribute  (ID::hpf,     s.hpf);
        s.link      = xml->getBoolAttribute (ID::link,    s.link);
        s.slam      = xml->getBoolAttribute (ID::slam,    s.slam);
        s.iron      = xml->getBoolAttribute (ID::iron,    s.iron);
        s.compIn    = xml->getBoolAttribute (ID::compIn,  s.compIn);

        apply (s);
        setCurrentName (file.getFileNameWithoutExtension());
        return true;
    }

    bool PresetManager::saveUser (const juce::File& file)
    {
        const auto s = capture();
        juce::XmlElement xml ("MateoBusCompressorPreset");
        xml.setAttribute ("version", 1);
        xml.setAttribute (ID::blend,     (double) s.blend);
        xml.setAttribute (ID::threshold, (double) s.threshold);
        xml.setAttribute (ID::makeup,    (double) s.makeup);
        xml.setAttribute (ID::ratio,     s.ratio);
        xml.setAttribute (ID::attack,    s.attack);
        xml.setAttribute (ID::release,   s.release);
        xml.setAttribute (ID::hpf,       s.hpf);
        xml.setAttribute (ID::link,      s.link);
        xml.setAttribute (ID::slam,      s.slam);
        xml.setAttribute (ID::iron,      s.iron);
        xml.setAttribute (ID::compIn,    s.compIn);

        file.getParentDirectory().createDirectory();
        if (! xml.writeTo (file))
            return false;

        setCurrentName (file.getFileNameWithoutExtension());
        return true;
    }

    juce::String PresetManager::getCurrentName() const
    {
        return apvts.state.getProperty ("presetName", "Default").toString();
    }

    void PresetManager::setCurrentName (const juce::String& name)
    {
        apvts.state.setProperty ("presetName", name, nullptr);
    }
}
