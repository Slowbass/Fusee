#include "PluginProcessor.h"
#include "PluginEditor.h"

using fus::Genre;

FuseeProcessor::FuseeProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Sortie", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "Fusee", createLayout())
{
    jassert (moteur.zonesTrouvees());
    for (const auto& d : fus::definitions())
    {
        valeurs.push_back (state.getRawParameterValue (d.id));
        parametres.push_back (state.getParameter (d.id));
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout FuseeProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < fus::nbParams; ++i)
    {
        const auto& d = fus::definitions()[(size_t) i];
        const juce::ParameterID pid { d.id, 1 };
        const auto nom = juce::String::fromUTF8 (d.nom);
        if (d.genre == Genre::Inverseur)
        {
            layout.add (std::make_unique<juce::AudioParameterBool> (pid, nom, d.init > 0.5f,
                juce::AudioParameterBoolAttributes().withStringFromValueFunction ([] (bool v, int) { return juce::String (v ? "Oui" : "Non"); })));
        }
        else if (d.genre == Genre::Choix)
        {
            juce::StringArray noms;
            for (auto* c : d.choix) noms.add (juce::String::fromUTF8 (c));
            layout.add (std::make_unique<juce::AudioParameterChoice> (pid, nom, noms, (int) d.init));
        }
        else
        {
            auto attributs = juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction ([this, i] (float v, int) { return juce::String::fromUTF8 (moteur.texte (i, v).c_str()); })
                .withValueFromStringFunction ([this, i, d] (const juce::String& t)
                {
                    // on accepte le texte affiché (ex. « Mineur 7 »), sinon un nombre
                    for (int k = 0; k <= 1000; ++k)
                    {
                        const float v = d.min + (d.max - d.min) * (float) k / 1000.0f;
                        if (juce::String::fromUTF8 (moteur.texte (i, v).c_str()).equalsIgnoreCase (t.trim())) return v;
                    }
                    const float x = t.replaceCharacter (',', '.').retainCharacters ("0123456789.-").getFloatValue();
                    return juce::jlimit (d.min, d.max, i == fus::pVolume ? x : x / 100.0f);
                });
            layout.add (std::make_unique<juce::AudioParameterFloat> (pid, nom, juce::NormalisableRange<float> (d.min, d.max), d.init, attributs));
        }
    }
    return layout;
}

bool FuseeProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto s = layouts.getMainOutputChannelSet();
    return s == juce::AudioChannelSet::stereo() || s == juce::AudioChannelSet::mono();
}

void FuseeProcessor::lireParametres()
{
    for (int i = 0; i < fus::nbParams; ++i) moteur.setParam (i, valeurs[(size_t) i]->load());
}

void FuseeProcessor::prepareToPlay (double sampleRate, int)
{
    lireParametres();
    moteur.prepare (sampleRate);
    setLatencySamples (moteur.latence());
}

void FuseeProcessor::traiterMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())                   moteur.noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())             moteur.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())          moteur.setPliage ((m.getPitchWheelValue() - 8192) / 8192.0);
    else if (m.isChannelPressure())     moteur.setPression (m.getChannelPressureValue() / 127.0);
    else if (m.isController())
    {
        const double v = m.getControllerValue() / 127.0;
        switch (m.getControllerNumber())
        {
            case 1:   moteur.setMolette (v); break;
            case 64:  moteur.setPedale (v >= 0.5); break;
            case 121: moteur.reinitialiserControles(); break;
            case 120:
            case 123: moteur.toutCouper(); break;
            default: break;
        }
    }
}

void FuseeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    lireParametres();

    // tempo et position de Cubase, pour l'arpégiateur et le LFO
    double bpm = 120, ppq = 0;
    bool lecture = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto q = pos->getPpqPosition()) { ppq = *q; lecture = pos->getIsPlaying(); }
        }
    moteur.setTempo (bpm, lecture, ppq);

    const int n = buffer.getNumSamples();
    if (n == 0 || buffer.getNumChannels() == 0)
    {
        for (const auto meta : midi) traiterMidi (meta.getMessage());
        return;
    }
    float* sortie = buffer.getWritePointer (0);
    int fait = 0;
    for (const auto meta : midi)        // rendu découpé aux instants exacts des notes
    {
        const int quand = juce::jlimit (0, n, meta.samplePosition);
        if (quand > fait) { moteur.process (sortie + fait, quand - fait); fait = quand; }
        traiterMidi (meta.getMessage());
    }
    if (fait < n) moteur.process (sortie + fait, n - fait);
    for (int ch = 1; ch < buffer.getNumChannels(); ++ch) buffer.copyFrom (ch, 0, buffer, 0, 0, n);
}

juce::AudioProcessorEditor* FuseeProcessor::createEditor() { return new FuseeEditor (*this); }

void FuseeProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = state.copyState().createXml()) copyXmlToBinary (*xml, destData);
}

void FuseeProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (state.state.getType()))
            state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FuseeProcessor(); }
