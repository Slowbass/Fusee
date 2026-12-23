#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Moteur.h"

class FuseeProcessor : public juce::AudioProcessor
{
public:
    FuseeProcessor();
    ~FuseeProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return juce::String::fromUTF8 ("D\xc3\xa9" "faut"); }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::RangedAudioParameter& parametre (int i) { return *parametres[(size_t) i]; }
    fus::Moteur& getMoteur() { return moteur; }
    void lireParametres();      // sans verrou : appelée par le son et par l'interface

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void traiterMidi (const juce::MidiMessage&);

    fus::Moteur moteur;
    juce::AudioProcessorValueTreeState state;
    std::vector<std::atomic<float>*> valeurs;
    std::vector<juce::RangedAudioParameter*> parametres;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FuseeProcessor)
};
