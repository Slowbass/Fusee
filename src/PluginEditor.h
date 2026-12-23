#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

// Façade dessinée par le code, à une taille de référence, puis mise à l'échelle de la fenêtre.
class FuseeEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit FuseeEditor (FuseeProcessor&);
    ~FuseeEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Bouton : juce::Slider
    {
        Bouton (FuseeProcessor&, int index, juce::String titre);
        void paint (juce::Graphics&) override;
        bool hitTest (int x, int y) override;
        void rafraichir();

        FuseeProcessor& proc;
        const int index;
        juce::String titre, texte;
        juce::SliderParameterAttachment lien;
    };

    // Inverseur à levier, 2 ou 3 positions, vertical ou horizontal.
    struct Levier : juce::Component, juce::SettableTooltipClient
    {
        Levier (FuseeProcessor&, int index, juce::String titre, bool horizontal, juce::StringArray etiquettes, std::vector<int> valeurs);
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        juce::Point<float> position (int i) const;

        juce::String titre;
        const bool horizontal;
        juce::StringArray etiquettes;
        std::vector<int> valeurs;       // valeur du paramètre à chaque position (haut -> bas, gauche -> droite)
        int valeur = 0;
        juce::ParameterAttachment lien;
    };

    struct Poussoir : juce::Component, juce::SettableTooltipClient
    {
        explicit Poussoir (FuseeProcessor&);
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;

        bool appuye = false;
        float lumiere = 0;
        juce::ParameterAttachment lien;
    };

    struct Facade : juce::Component
    {
        explicit Facade (FuseeProcessor&);
        void paint (juce::Graphics&) override;

        FuseeProcessor& proc;
        juce::OwnedArray<Bouton> boutons;
        juce::OwnedArray<Levier> leviers;
        Poussoir lancer;
        float led = 0;
    };

    void timerCallback() override;

    FuseeProcessor& proc;
    Facade facade;
    int etatLegendes = -1;
    juce::TooltipWindow bulles { this, 600 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FuseeEditor)
};
