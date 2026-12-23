# Fusee

Synthétiseur monophonique VST3 (Windows, pour Cubase), dans l'esprit des petits synthés à un oscillateur
qui se multiplie : basses acides, leads, accords à une touche, arpèges. Il s'inspire du principe du Waldorf Rocket,
sans schéma ni mesure de l'appareil : ce n'est pas une copie, et il n'a aucun lien avec Waldorf.

![Interface](docs/interface.png)

Mode d'emploi : [INSTALLATION.txt](INSTALLATION.txt).

## Le son

- **Oscillateur** : 1 à 8 dents-de-scie (désaccord, 11 intervalles et accords, unisson réparti sur les notes jouées), synchro avec
  sa propre enveloppe, ou onde carrée à largeur variable avec modulation et seconde impulsion.
- **Filtre** 12 dB/octave passe-bas, passe-bande, passe-haut, qui siffle tout seul à fond de résonance ; saturation **Boost**.
- **Enveloppe** avec attaque réglable, chute, maintien et relâchement.
- **LFO** ou **arpégiateur** (4 octaves, 3 sens, 8 motifs rythmiques), calés sur le tempo de Cubase ou libres.

## Comment c'est fait

- `dsp/fusee.dsp` : filtre, saturation et volume, en [Faust](https://faust.grame.fr).
- `src/Moteur.h` : notes, arpégiateur, oscillateurs sans repliement, enveloppes et LFO. Le tout tourne à 4 fois la fréquence de Cubase.
- `src/PluginProcessor.*`, `src/PluginEditor.*` : l'enveloppe [JUCE 8](https://juce.com) (paramètres automatisables, façade).
- `scripts/generate.sh` : régénère `generated/FaustFusee.h` à partir du code Faust.
- `outils/rendu.cpp` : joue un scénario (`outils/scenario_demo.txt`) hors Cubase et écrit un WAV.
- `.github/workflows/build.yml` : compilation Windows et test avec pluginval.

## Compiler

```
scripts/generate.sh /chemin/vers/faust /chemin/vers/faust/libraries
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
