// Moteur de Fusee : notes, arpégiateur, oscillateurs, enveloppes et LFO.
// Le filtre, la saturation et le volume sont en Faust (dsp/fusee.dsp).
// Aucune dépendance à JUCE : utilisable aussi par outils/rendu.cpp.
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "FaustBase.h"
#include "FaustFusee.h"

namespace fus
{

enum Param
{
    pForme, pOnde, pAccord, pGlisse,
    pType, pSuivi, pCoupure, pResonance, pModEnv, pBoost,
    pAttaque, pChute, pMaintien, pRelachement,
    pCible, pProfondeur, pVitesse, pFormeLfo, pSynchro,
    pLancer, pVolume,
    nbParams
};

enum class Genre { Bouton, Inverseur, Choix };

struct ParamDef
{
    const char* id;
    const char* nom;
    Genre genre;
    float min, max, init;
    std::vector<const char*> choix;
};

// Les identifiants ne doivent plus changer : les projets Cubase s'en servent.
inline const std::vector<ParamDef>& definitions()
{
    static const std::vector<ParamDef> d {
        { "forme",       "Forme d'onde",          Genre::Choix, 0, 1, 0, { "Dent de scie", "Carré" } },
        { "onde",        "Onde",                  Genre::Bouton, 0, 1, 0.71f, {} },
        { "accord",      "Accord",                Genre::Bouton, 0, 1, 0.33f, {} },
        { "glisse",      "Glissé",                Genre::Bouton, 0, 1, 0, {} },
        { "type",        "Type de filtre",        Genre::Choix, 0, 2, 0, { "Passe-bas", "Passe-bande", "Passe-haut" } },
        { "suivi",       "Suivi de clavier",      Genre::Choix, 0, 2, 1, { "Non", "50 %", "100 %" } },
        { "coupure",     "Coupure",               Genre::Bouton, 0, 1, 0.45f, {} },
        { "resonance",   "Résonance",             Genre::Bouton, 0, 1, 0.35f, {} },
        { "modenv",      "Mod. enveloppe",        Genre::Bouton, 0, 1, 0.45f, {} },
        { "boost",       "Boost",                 Genre::Inverseur, 0, 1, 0, {} },
        { "attaque",     "Attaque",               Genre::Bouton, 0, 1, 0, {} },
        { "chute",       "Chute",                 Genre::Bouton, 0, 1, 0.55f, {} },
        { "maintien",    "Maintien",              Genre::Inverseur, 0, 1, 1, {} },
        { "relachement", "Relâchement",           Genre::Inverseur, 0, 1, 1, {} },
        { "cible",       "Cible LFO / Arpège",    Genre::Choix, 0, 2, 1, { "Hauteur", "Filtre", "Arpège" } },
        { "profondeur",  "Profondeur / Étendue",  Genre::Bouton, 0, 1, 0, {} },
        { "vitesse",     "Vitesse",               Genre::Bouton, 0, 1, 0.7f, {} },
        { "formelfo",    "Forme LFO / Sens",      Genre::Choix, 0, 2, 1, { "Dent de scie / Hasard", "Triangle / Alterné", "Carré / Montant" } },
        { "synchro",     "Synchro tempo",         Genre::Inverseur, 0, 1, 1, {} },
        { "lancer",      "Lancer",                Genre::Inverseur, 0, 1, 0, {} },
        { "volume",      "Volume",                Genre::Bouton, -40, 6, -6, {} },
    };
    return d;
}

constexpr int nbOsc = 8;

//==============================================================================
// Accords du bouton « Accord » (moitié droite) : écarts en demi-tons, dans l'ordre d'ajout.
struct AccordDef { const char* nom; std::array<int, nbOsc> notes; };
inline const std::array<AccordDef, 12>& accords()
{
    static const std::array<AccordDef, 12> a { {
        { "Octaves",         { 0, 12, -12, 0, 12, 24, -12, 0 } },
        { "Quinte",          { 0, 7, 12, -12, 19, 0, 24, 7 } },
        { "Quarte",          { 0, 5, 12, -12, 17, 0, 24, 5 } },
        { "Sus 2",           { 0, 7, 2, 12, 14, 19, -12, 24 } },
        { "Sus 4",           { 0, 7, 5, 12, 17, 19, -12, 24 } },
        { "Mineur",          { 0, 7, 3, 12, 15, 19, -12, 24 } },
        { "Majeur",          { 0, 7, 4, 12, 16, 19, -12, 24 } },
        { "Mineur 7",        { 0, 7, 3, 10, 12, 15, -12, 19 } },
        { "Septième",        { 0, 7, 4, 10, 12, 16, -12, 19 } },
        { "Majeur 7",        { 0, 7, 4, 11, 12, 16, -12, 19 } },
        { "Mineur 9",        { 0, 7, 3, 10, 14, 12, -12, 19 } },
        { "Unisson",         { 0, 0, 0, 0, 0, 0, 0, 0 } },   // les 8 dents se répartissent sur les notes jouées
    } };
    return a;
}

// Intervalles de la seconde impulsion (onde carrée, moitié droite), en demi-tons.
inline const std::array<int, 10>& intervalles()
{
    static const std::array<int, 10> a { 2, 3, 4, 5, 7, 9, 10, 12, 19, 24 };
    return a;
}

// Motifs de l'arpégiateur : x note, X note une octave plus haut, / note liée avec glissé,
// _ note prolongée, - silence.
inline const std::array<const char*, 8>& motifs()
{
    static const std::array<const char*, 8> m {
        "x-xx-xx-",
        "x--x--x-",
        "xxx-xx-x",
        "x-X-x-xX",
        "xx/-xx/X",
        "x_/_x-X/",
        "x--xx-/_x-xx--X/",
        "xxX-x/x-xX-xx/X/",
    };
    return m;
}

struct Division { double temps; const char* nom; };
inline const std::array<Division, 13>& divisionsLfo()
{
    static const std::array<Division, 13> d { {
        { 32, "8 mesures" }, { 16, "4 mesures" }, { 8, "2 mesures" }, { 4, "1 mesure" }, { 2, "1/2" }, { 4.0 / 3, "1/2 triolet" },
        { 1, "1/4" }, { 2.0 / 3, "1/4 triolet" }, { 0.5, "1/8" }, { 1.0 / 3, "1/8 triolet" }, { 0.25, "1/16" }, { 1.0 / 6, "1/16 triolet" }, { 0.125, "1/32" } } };
    return d;
}
inline const std::array<Division, 9>& divisionsArp()
{
    static const std::array<Division, 9> d { {
        { 4, "1 mesure" }, { 2, "1/2" }, { 1, "1/4" }, { 2.0 / 3, "1/4 triolet" }, { 0.5, "1/8" }, { 1.0 / 3, "1/8 triolet" },
        { 0.25, "1/16" }, { 1.0 / 6, "1/16 triolet" }, { 0.125, "1/32" } } };
    return d;
}

//==============================================================================
// Lois des boutons (partagées par le son et par l'affichage)
template <typename T> int indice (float v, const T& liste)      // 0..1 -> élément de la liste
{
    return std::clamp ((int) (v * (float) liste.size()), 0, (int) liste.size() - 1);
}
inline float moitieDroite (float v)        { return std::clamp ((v - 0.52f) / 0.48f, 0.0f, 1.0f); }
inline float moitieGauche (float v)        { return std::clamp ((0.48f - v) / 0.48f, 0.0f, 1.0f); }   // 0 au centre, 1 à fond
inline int   nombreDents (float v)         { return v <= 0.52f ? 1 : std::clamp (2 + (int) (moitieDroite (v) * 7.0f), 2, nbOsc); }
inline double tempsSynchro (float v)       { return 20.0 * std::pow (0.02 / 20.0, std::clamp (v / 0.48, 0.0, 1.0)); }
inline double tempsAttaque (float v)       { return 0.0008 * std::pow (3.0 / 0.0008, (double) v); }
inline double tempsChute (float v)         { return 0.02 * std::pow (12.0 / 0.02, (double) v); }
inline double tempsGlisse (float v)        { return v < 0.01f ? 0.0 : 0.01 * std::pow (300.0, (double) v); }
inline double coupureHz (double v)         { return 20.0 * std::pow (1000.0, v); }
inline double lfoHz (float v)              { return 0.05 * std::pow (1000.0, (double) v); }
inline double arpBpm (float v)             { return 24.0 * std::pow (25.0, (double) v); }
inline double desaccordCents (float g)     { return 70.0 * (double) g * g; }
inline bool   auHasard (float v)           { return v < 0.01f; }
inline double lfoDemiTons (float v)        // profondeur sur la hauteur : fine à gauche, par demi-tons à droite
{
    return v <= 0.5f ? 2.0 * v * 2.0 * v : (double) (1 + (int) std::lround ((v - 0.5f) * 2.0f * 23.0f));
}

inline std::string format (const char* f, double x)
{
    char b[48]; std::snprintf (b, sizeof b, f, x);
    std::string s (b);
    for (auto& c : s) if (c == '.') c = ',';
    return s;
}
inline std::string texteTemps (double s)   { return s < 1.0 ? format (s < 0.01 ? "%.1f ms" : "%.0f ms", s * 1000) : format ("%.1f s", s); }
inline std::string texteHz (double f)      { return f < 10 ? format ("%.2f Hz", f) : f < 1000 ? format ("%.0f Hz", f) : format ("%.1f kHz", f / 1000); }

//==============================================================================
class Moteur
{
public:
    Moteur()
    {
        for (int i = 0; i < nbParams; ++i) p[(size_t) i].store (definitions()[(size_t) i].init);
        faust = std::make_unique<FaustFusee>();
        Zones z; faust->buildUserInterface (&z);
        zType = z.type; zBoost = z.boost; zVolume = z.volume;
    }

    bool zonesTrouvees() const { return zType && zBoost && zVolume; }

    void setParam (int i, float v) { p[(size_t) i].store (v, std::memory_order_relaxed); }
    float getParam (int i) const   { return p[(size_t) i].load (std::memory_order_relaxed); }

    // Texte affiché pour un bouton ; il dépend parfois d'un autre réglage (forme d'onde, cible, synchro).
    std::string texte (int i, float v) const
    {
        const bool scie = getParam (pForme) < 0.5f;
        const bool arp = getParam (pCible) > 1.5f;
        const bool sync = getParam (pSynchro) > 0.5f;
        switch (i)
        {
            case pOnde:
                if (scie)
                {
                    if (v < 0.48f) return v < 0.01f ? "Synchro fixe" : "Synchro " + texteTemps (tempsSynchro (v));
                    const int n = nombreDents (v);
                    return n == 1 ? "1 dent" : std::to_string (n) + " dents";
                }
                if (v < 0.005f) return "Muet";
                if (v <= 0.52f) return "Largeur " + format ("%.0f %%", 50.0 * std::min (1.0, v / 0.48));
                return "PWM " + format ("%.0f %%", 100.0 * pwmProfondeur (v)) + " " + texteHz (pwmHz (v));
            case pAccord:
                if (scie && getParam (pOnde) < 0.48f) return "Départ +" + format ("%.1f demi-tons", 48.0 * v);
                if (v >= 0.48f && v <= 0.52f) return "Juste";
                if (v < 0.48f) return format ("± %.1f cents", desaccordCents (moitieGauche (v)) * (scie ? 1.0 : 0.5));
                if (scie) return accords()[(size_t) indice (moitieDroite (v), accords())].nom;
                return "+" + std::to_string (intervalles()[(size_t) indice (moitieDroite (v), intervalles())]) + " demi-tons";
            case pGlisse:     return v < 0.01f ? "Non" : texteTemps (tempsGlisse (v));
            case pCoupure:    return texteHz (coupureHz (v));
            case pAttaque:    return texteTemps (tempsAttaque (v));
            case pChute:      return texteTemps (tempsChute (v));
            case pProfondeur:
                if (arp)
                {
                    if (v < 0.5f) { const int o = 1 + std::min (3, (int) (v * 8.0f)); return std::to_string (o) + (o > 1 ? " octaves" : " octave"); }
                    return "Motif " + std::to_string (1 + indice (v * 2.0f - 1.0f, motifs()));
                }
                if (getParam (pCible) < 0.5f) return format (v > 0.5f ? "%.0f demi-tons" : "%.2f demi-ton", lfoDemiTons (v));
                return format ("%.0f %%", 100.0 * v);
            case pVitesse:
                if (arp) return sync ? std::string (divisionsArp()[(size_t) indice (v, divisionsArp())].nom) : format ("%.0f BPM", arpBpm (v));
                if (auHasard (v)) return "Hasard par note";
                return sync ? std::string (divisionsLfo()[(size_t) indice (v, divisionsLfo())].nom) : texteHz (lfoHz (v));
            case pVolume:     return format ("%.1f dB", v);
            default:          return format ("%.0f %%", 100.0 * v);
        }
    }

    //==========================================================================
    void prepare (double frequence)
    {
        fs = frequence;
        sur = fs > 150000 ? 1 : fs > 80000 ? 2 : 4;
        fso = fs * sur;
        faust->init ((int) std::lround (fso));
        calculerFir();
        for (auto& v : tampon) v.assign ((size_t) (bloc * sur), 0);
        graine = 0x1234567;
        for (auto& o : osc) { o = {}; o.phase = 0.5 * (1.0 + hasard()); }
        maitre = 0; lfoPhase = pwmPhase = vibPhase = 0;
        lisse[0] = getParam (pCoupure); lisse[1] = getParam (pResonance); lisse[2] = getParam (pModEnv);
        lisse[3] = getParam (pProfondeur); lisse[4] = getParam (pOnde); lisse[5] = getParam (pAccord);
        lissage = 1.0 - std::exp (-1.0 / (0.004 * fs));
        toutCouper();
        envA = envF = 0; silence = 1 << 30;
    }

    int latence() const { return sur == 1 ? 0 : ((int) tailleFir - sur) / (2 * sur); }

    void setTempo (double b, bool enLecture, double position)
    {
        bpm = b > 1 ? b : 120; lecture = enLecture; ppq = position;
    }

    //==========================================================================
    void noteOn (int n, float vel)
    {
        dernierNumero.store (n);
        retirer (n);
        if (nbTenues == maxNotes) { std::copy (tenues.begin() + 1, tenues.end(), tenues.begin()); --nbTenues; }
        const bool lie = nbTenues > 0;
        tenues[(size_t) nbTenues++] = { n, vel, true };
        attribuer();
        if (modeArp())
        {
            if (! lie) demarrerArp();
            return;
        }
        declencher (n, vel, lie, lie ? tempsGlisse (getParam (pGlisse)) : 0.0);
    }

    void noteOff (int n)
    {
        for (int i = 0; i < nbTenues; ++i)
            if (tenues[(size_t) i].numero == n)
            {
                if (pedale) { tenues[(size_t) i].enfoncee = false; return; }
                relacher (i);
                return;
            }
    }

    void setPedale (bool on)
    {
        pedale = on;
        if (! on)
            for (int i = nbTenues; --i >= 0;)
                if (! tenues[(size_t) i].enfoncee) relacher (i);
    }

    void toutCouper() { nbTenues = 0; porte = false; arpActif = false; pedale = false; }
    void reinitialiserControles() { molette = pression = pliage = 0; setPedale (false); }
    void setPliage (double x)   { pliage = x * 12.0; }      // ± 12 demi-tons
    void setMolette (double x)  { molette = x; }
    void setPression (double x) { pression = x; }

    // pour l'interface : témoins lumineux
    std::atomic<float> temoinLfo { 0.0f }, temoinNote { 0.0f };

    //==========================================================================
    void process (float* sortie, int n)
    {
        surveillerCommandes();
        *zType = (FAUSTFLOAT) std::lround (getParam (pType));
        *zBoost = getParam (pBoost) > 0.5f ? 1 : 0;
        *zVolume = getParam (pVolume);
        while (n > 0)
        {
            const int m = std::min (n, bloc);
            morceau (sortie, m);
            sortie += m; n -= m;
        }
        temoinNote.store ((float) envA, std::memory_order_relaxed);
    }

private:
    static constexpr int bloc = 64, maxNotes = 16;
    using Nombre = FAUSTFLOAT;

    struct Zones : UI
    {
        FAUSTFLOAT *type = nullptr, *boost = nullptr, *volume = nullptr;
        void range (const char* l, FAUSTFLOAT* z)
        {
            if (! std::strcmp (l, "type")) type = z;
            if (! std::strcmp (l, "boost")) boost = z;
            if (! std::strcmp (l, "volume")) volume = z;
        }
        void openTabBox (const char*) override {}
        void openHorizontalBox (const char*) override {}
        void openVerticalBox (const char*) override {}
        void closeBox() override {}
        void addButton (const char* l, FAUSTFLOAT* z) override { range (l, z); }
        void addCheckButton (const char* l, FAUSTFLOAT* z) override { range (l, z); }
        void addVerticalSlider (const char* l, FAUSTFLOAT* z, FAUSTFLOAT, FAUSTFLOAT, FAUSTFLOAT, FAUSTFLOAT) override { range (l, z); }
        void addHorizontalSlider (const char* l, FAUSTFLOAT* z, FAUSTFLOAT, FAUSTFLOAT, FAUSTFLOAT, FAUSTFLOAT) override { range (l, z); }
        void addNumEntry (const char* l, FAUSTFLOAT* z, FAUSTFLOAT, FAUSTFLOAT, FAUSTFLOAT, FAUSTFLOAT) override { range (l, z); }
    };

    struct Note { int numero; float vel; bool enfoncee; };

    // Un oscillateur. Chaque saut de la forme d'onde est arrondi sur deux échantillons
    // (polyBLEP), ce qui évite le repliement dans l'aigu.
    struct Osc
    {
        double phase = 0, inc = 0, gain = 0, note = 60;
        double enAttente = 0, correction = 0;
        bool haut = false;

        void saut (double h, double d)      // saut de hauteur h, survenu d échantillon plus tôt
        {
            d = std::clamp (d, 0.0, 1.0);
            enAttente += h * 0.5 * d * d;
            correction -= h * 0.5 * (1 - d) * (1 - d);
        }
        double sortir (double brut)
        {
            const double y = enAttente;
            enAttente = brut + correction; correction = 0;
            return y;
        }
        double scie()
        {
            phase += inc;
            if (phase >= 1) { phase -= 1; saut (-2, phase / inc); }
            return sortir (2 * phase - 1);
        }
        double scieSynchro (bool remise, double d)     // remise à zéro par l'oscillateur maître
        {
            if (remise)
            {
                double q = phase + inc * (1 - d);
                if (q >= 1) { q -= 1; saut (-2, d + q / inc); }
                saut (-2 * q, d);
                phase = inc * d;
                return sortir (2 * phase - 1);
            }
            return scie();
        }
        double impulsion (double largeur)
        {
            phase += inc;
            if (phase >= 1)
            {
                phase -= 1;
                if (! haut) { haut = true; saut (2, phase / inc); }
            }
            if (haut && phase >= largeur) { haut = false; saut (-2, (phase - largeur) / inc); }
            return sortir ((haut ? 1.0 : -1.0) + 1.0 - 2.0 * largeur);
        }
    };

    static double pwmProfondeur (float v) { return std::clamp ((double) moitieDroite (v) / 0.6, 0.0, 1.0); }
    static double pwmHz (float v)         { return 0.4 * std::pow (20.0, std::clamp ((moitieDroite (v) - 0.6) / 0.4, 0.0, 1.0)); }

    double hasard()      // -1..1
    {
        graine ^= graine << 13; graine ^= graine >> 17; graine ^= graine << 5;
        return (double) graine / 2147483648.0 - 1.0;
    }

    bool modeArp() const { return getParam (pCible) > 1.5f; }
    bool modeUnisson() const
    {
        const float a = getParam (pAccord);
        return getParam (pForme) < 0.5f && getParam (pOnde) >= 0.48f && a > 0.52f
            && indice (moitieDroite (a), accords()) == (int) accords().size() - 1;
    }

    //==========================================================================
    void retirer (int n)
    {
        for (int i = 0; i < nbTenues; ++i)
            if (tenues[(size_t) i].numero == n) { enlever (i); return; }
    }
    void enlever (int i)
    {
        std::copy (tenues.begin() + i + 1, tenues.begin() + nbTenues, tenues.begin() + i);
        --nbTenues;
    }
    void relacher (int i)
    {
        const bool derniere = i == nbTenues - 1;
        enlever (i);
        // unisson : on attend 40 ms avant de redistribuer les dents, pour qu'un accord relâché
        // d'un coup s'éteigne en entier au lieu de se réduire à sa dernière note
        attenteAttribution = (int) (0.04 * fs);
        if (nbTenues == 0) { porte = false; arpActif = false; return; }
        if (modeArp()) return;
        // une note encore tenue reprend la main, sans relancer l'enveloppe
        if (derniere) noteCourante = tenues[(size_t) nbTenues - 1].numero;
        glisser (tempsGlisse (getParam (pGlisse)));
    }

    void attribuer()
    {
        attenteAttribution = 0;
        for (int k = 0; k < nbOsc && nbTenues > 0; ++k)
            attribution[(size_t) k] = tenues[(size_t) (nbTenues - 1 - k % nbTenues)].numero;
        if (nbTenues > 0) nbAttribuees = std::min (nbTenues, nbOsc);
    }

    void glisser (double duree)
    {
        coefGlisse = duree <= 0 ? 1.0 : 1.0 - std::exp (-4.0 / (duree * fs));
    }

    void declencher (int n, float vel, bool lie, double glisse)
    {
        noteCourante = n;
        glisser (glisse);
        velocite = vel;
        const bool enveloppeUnique = getParam (pMaintien) > 0.5f && getParam (pRelachement) > 0.5f;
        if (! (lie && enveloppeUnique && porte)) { monteeA = monteeF = true; envSync = 1.0; }
        porte = true;
        hasardNote = hasard();
        silence = 0;
    }

    //==========================================================================
    double dureePas() const     // en temps (synchro) ; sinon l'horloge avance d'un pas par unité
    {
        return getParam (pSynchro) > 0.5f ? divisionsArp()[(size_t) indice (getParam (pVitesse), divisionsArp())].temps : 1.0;
    }
    bool caleSurCubase() const { return lecture && getParam (pSynchro) > 0.5f; }

    void demarrerArp()
    {
        arpActif = true; posArp = -1; sensArp = 1; posMotif = 0;
        if (! caleSurCubase()) horloge = 0;
        const double x = positionArp();
        dernierPas = (long long) std::floor (x);
        attendre = x - (double) dernierPas > 0.35;     // note jouée un peu en avance : on attend le pas suivant
        if (! attendre) pasArp();
    }
    double positionArp() const { return (caleSurCubase() ? ppq : horloge) / dureePas() + 1.0e-6; }

    char symbole (int k) const
    {
        const float v = getParam (pProfondeur);
        if (v < 0.5f) return 'x';
        const char* m = motifs()[(size_t) indice (v * 2.0f - 1.0f, motifs())];
        return m[k % (int) std::strlen (m)];
    }

    void pasArp()
    {
        const char s = symbole (posMotif++);
        if (s == '-') { porte = false; return; }
        if (s == '_') return;

        std::array<Note, maxNotes> t = tenues;
        std::sort (t.begin(), t.begin() + nbTenues, [] (const Note& a, const Note& b) { return a.numero < b.numero; });
        const float v = getParam (pProfondeur);
        const int octaves = v < 0.5f ? 1 + std::min (3, (int) (v * 8.0f)) : 1;
        const int total = nbTenues * octaves;
        const int sens = (int) std::lround (getParam (pFormeLfo));
        if (sens == 0) posArp = std::min (total - 1, (int) (0.5 * (1.0 + hasard()) * total));
        else if (sens == 2 || total == 1) posArp = (posArp + 1) % total;
        else
        {
            if (posArp + sensArp >= total) sensArp = -1;
            else if (posArp + sensArp < 0) sensArp = 1;
            posArp = std::clamp (posArp + sensArp, 0, total - 1);
        }
        const auto& note = t[(size_t) (posArp % nbTenues)];
        const int numero = note.numero + 12 * (posArp / nbTenues) + (s == 'X' ? 12 : 0);
        const bool liee = s == '/';
        const double g = tempsGlisse (getParam (pGlisse));
        if (liee && porte)      // note liée : glissé, sans relancer l'enveloppe
        {
            noteCourante = numero; glisser (g > 0 ? g : 0.06); hasardNote = hasard();
        }
        else declencher (numero, note.vel, false, 0.0);
    }

    void avancerArp()
    {
        if (! arpActif || nbTenues == 0) return;
        const double x = positionArp();
        const auto pas = (long long) std::floor (x);
        if (pas != dernierPas) { dernierPas = pas; attendre = false; pasArp(); }
        else if (! attendre && porte && x - (double) pas >= 0.55)
        {
            const char suivant = symbole (posMotif);
            if (suivant != '/' && suivant != '_') porte = false;
        }
    }

    // Changements de cible et bouton « Lancer »
    void surveillerCommandes()
    {
        const bool arp = modeArp();
        if (arp != etaitArp)
        {
            etaitArp = arp; arpActif = false; porte = false;
            if (nbTenues > 0)
            {
                if (arp) demarrerArp();
                else { const auto t = tenues[(size_t) nbTenues - 1]; declencher (t.numero, t.vel, false, 0.0); }
            }
        }
        const bool l = getParam (pLancer) > 0.5f;
        if (l != etaitLance)
        {
            etaitLance = l;
            if (l) { noteLancee = dernierNumero.load(); noteOn (noteLancee, 0.8f); }
            else noteOff (noteLancee);
        }
    }

    //==========================================================================
    void morceau (float* sortie, int m)
    {
        const bool scie = getParam (pForme) < 0.5f;
        const double cible[6] { getParam (pCoupure), getParam (pResonance), getParam (pModEnv), getParam (pProfondeur), getParam (pOnde), getParam (pAccord) };
        const bool maintien = getParam (pMaintien) > 0.5f, relachement = getParam (pRelachement) > 0.5f;
        const double tc = tempsChute (getParam (pChute));
        const double coefChute = std::exp (-4.6 / (tc * fs)), coefCoupe = std::exp (-1.0 / (0.002 * fs));
        const double pasAttaque = 1.0 / (tempsAttaque (getParam (pAttaque)) * fs);
        const int cibleLfo = (int) std::lround (getParam (pCible)), formeLfo = (int) std::lround (getParam (pFormeLfo));
        const float vitesse = getParam (pVitesse);
        const bool sync = getParam (pSynchro) > 0.5f, fige = auHasard (vitesse);
        const double divLfo = divisionsLfo()[(size_t) indice (vitesse, divisionsLfo())].temps;
        const double beats = bpm / 60.0 / fs;
        const double suivi = 0.5 * std::lround (getParam (pSuivi));
        const double pasHorloge = sync ? beats : arpBpm (vitesse) * 2.0 / 60.0 / fs;

        for (int i = 0; i < m; ++i)
        {
            for (int k = 0; k < 6; ++k) lisse[k] += lissage * (cible[k] - lisse[k]);

            if (attenteAttribution > 0 && --attenteAttribution == 0) attribuer();

            // horloges
            avancerArp();
            horloge += pasHorloge;
            if (sync && lecture) { const double x = ppq / divLfo; lfoPhase = x - std::floor (x); }
            else { lfoPhase += sync ? beats / divLfo : lfoHz (vitesse) / fs; lfoPhase -= std::floor (lfoPhase); }
            if (lecture) ppq += beats;

            // LFO
            double l = formeLfo == 0 ? 1 - 2 * lfoPhase
                     : formeLfo == 1 ? 1 - 4 * std::abs (lfoPhase - 0.5) : (lfoPhase < 0.5 ? 1.0 : -1.0);
            if (fige) l = hasardNote;
            else if (formeLfo == 2 && cibleLfo == 0) l = 0.5 * (l + 1);     // carré sur la hauteur : vers le haut seulement
            lfo += (l - lfo) * lissageLfo();
            vibPhase += 5.5 / fs; vibPhase -= std::floor (vibPhase);

            // enveloppes
            if (monteeA) { envA += pasAttaque; if (envA >= 1) { envA = 1; monteeA = false; } }
            else if (porte) { if (! maintien) envA *= coefChute; }
            if (! porte) { monteeA = monteeF = false; envA *= relachement ? coefChute : coefCoupe; }
            if (monteeF) { envF += pasAttaque; if (envF >= 1) { envF = 1; monteeF = false; } }
            else envF *= (porte || relachement) ? coefChute : coefCoupe;
            if (envA < 1.0e-5 && ! porte) { envA = 0; if (silence < (1 << 30)) ++silence; } else silence = 0;

            // hauteurs
            const float onde = (float) lisse[4], accord = (float) lisse[5];
            const bool synchro = scie && onde < 0.48f;
            const double commun = pliage + 0.5 * molette * std::sin (6.283185307179586 * vibPhase)
                                + (cibleLfo == 0 ? lfo * lfoDemiTons ((float) lisse[3]) : 0.0);
            const int nb = regler (scie, synchro, onde, accord, commun);
            juste += 0.002 * ((1.0 / std::sqrt ((double) nb)) - juste);

            // filtre
            const double octaves = lisse[2] * 8.0 * envF * (0.3 + 0.7 * velocite)
                                 + suivi * (osc[0].note + pliage - 60.0) / 12.0
                                 + (cibleLfo == 1 ? 4.0 * lisse[3] * lfo : 0.0) + 3.0 * pression;
            const double fc = std::clamp (coupureHz (lisse[0]) * std::exp2 (octaves), 16.0, 21000.0);

            pwmPhase += pwmHz (onde) / fs; pwmPhase -= std::floor (pwmPhase);
            const double largeur = onde <= 0.52f ? 0.5 * std::min (1.0, onde / 0.48)
                                 : 0.5 - 0.46 * pwmProfondeur (onde) * (0.5 - 0.5 * std::cos (6.283185307179586 * pwmPhase));

            for (int s = 0; s < sur; ++s)
            {
                double x = 0;
                if (silence < 4096)
                {
                    if (synchro)
                    {
                        maitre += incMaitre;
                        const bool remise = maitre >= 1;
                        if (remise) maitre -= 1;
                        x = osc[0].gain * osc[0].scieSynchro (remise, remise ? maitre / incMaitre : 0.0);
                    }
                    else if (scie) { for (auto& o : osc) if (o.gain > 1.0e-4) x += o.gain * o.scie(); }
                    else           { for (int k = 0; k < 2; ++k) if (osc[(size_t) k].gain > 1.0e-4) x += 0.7 * osc[(size_t) k].gain * osc[(size_t) k].impulsion (largeur); }
                }
                const auto j = (size_t) (i * sur + s);
                tampon[0][j] = (Nombre) (x * juste * 0.8 + 1.0e-5 * hasard());     // souffle infime : il amorce le sifflement du filtre
                tampon[1][j] = (Nombre) fc;
                tampon[2][j] = (Nombre) lisse[1];
                tampon[3][j] = (Nombre) envA;
            }
        }
        temoinLfo.store (cibleLfo == 2 ? (porte ? 1.0f : 0.0f) : (float) (0.5 + 0.5 * lfo), std::memory_order_relaxed);

        if (silence > 4096 + bloc + (int) tailleFir) { std::fill (sortie, sortie + m, 0.0f); return; }
        FAUSTFLOAT* in[4] { tampon[0].data(), tampon[1].data(), tampon[2].data(), tampon[3].data() };
        FAUSTFLOAT* out[1] { tampon[4].data() };
        faust->compute (m * sur, in, out);
        reduire (sortie, m);
    }

    double lissageLfo() const { return 1.0 - std::exp (-1.0 / (0.0007 * fs)); }

    // Hauteur et niveau de chaque oscillateur ; renvoie le nombre d'oscillateurs voulus.
    int regler (bool scie, bool synchro, float onde, float accord, double commun)
    {
        static constexpr std::array<double, nbOsc> ecart { 0.0, 1.0, -0.93, 0.55, -0.61, 0.27, -0.33, 0.81 };
        const float droite = moitieDroite (accord), gauche = moitieGauche (accord);
        const bool unisson = modeUnisson();
        int nb = scie ? (synchro ? 1 : nombreDents (onde)) : (accord >= 0.48f && accord <= 0.52f ? 1 : 2);
        if (unisson) nb = std::max (nb, modeArp() ? 1 : nbAttribuees);

        for (int k = 0; k < nbOsc; ++k)
        {
            auto& o = osc[(size_t) k];
            const int but = unisson && ! modeArp() ? attribution[(size_t) k] : noteCourante;
            if (coefGlisse >= 1) o.note = but; else o.note += coefGlisse * (but - o.note);
            o.gain += lissage * ((k < nb ? 1.0 : 0.0) - o.gain);

            double demi = 0;
            if (scie && ! synchro)
            {
                if (droite > 0) demi = accords()[(size_t) indice (droite, accords())].notes[(size_t) k] + ecart[(size_t) k] * (unisson ? 0.09 : 0.04);
                else demi = ecart[(size_t) k] * desaccordCents (gauche) / 100.0;
            }
            else if (! scie && k == 1)
                demi = droite > 0 ? intervalles()[(size_t) indice (droite, intervalles())] + 0.03 : desaccordCents (gauche) / 100.0;

            double f = 440.0 * std::exp2 ((o.note + demi + commun - 69.0) / 12.0);
            if (synchro && k == 0)
            {
                incMaitre = std::min (0.25, f / fso);
                const float v = onde;
                if (v >= 0.01f) envSync *= std::exp (-4.6 / (tempsSynchro (v) * fs));
                f *= std::exp2 (4.0 * accord * (v < 0.01f ? 1.0 : envSync));
            }
            o.inc = std::min (0.25, f / fso);
        }
        return nb;
    }

    //==========================================================================
    // Retour à la fréquence d'échantillonnage de Cubase (filtre anti-repliement, fenêtre de Kaiser)
    void calculerFir()
    {
        tailleFir = (size_t) (32 * sur);
        fir.assign (tailleFir, 0.0); passe.assign (tailleFir * 2, 0.0); ecrit = 0;
        const double fcN = (sur == 4 ? 22050.0 : 24000.0) / fso * (fs / (sur == 4 ? 44100.0 : 48000.0));
        const double centre = 0.5 * (double) (tailleFir - 1);
        double somme = 0;
        for (size_t i = 0; i < tailleFir; ++i)
        {
            const double x = (double) i - centre, r = x / (centre + 0.5);
            const double a = 2 * 3.141592653589793 * fcN * 0.97 * x;
            fir[i] = (std::abs (a) < 1e-9 ? 1.0 : std::sin (a) / a) * bessel (6.8 * std::sqrt (1 - r * r));
            somme += fir[i];
        }
        for (auto& c : fir) c /= somme;
    }
    static double bessel (double x)
    {
        double s = 1, t = 1;
        for (int k = 1; k < 30; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; }
        return s;
    }
    void reduire (float* sortie, int m)
    {
        const auto& e = tampon[4];
        for (int i = 0; i < m; ++i)
        {
            if (sur == 1) { sortie[i] = (float) e[(size_t) i]; continue; }
            for (int s = 0; s < sur; ++s)
            {
                passe[ecrit] = passe[ecrit + tailleFir] = e[(size_t) (i * sur + s)];
                ecrit = (ecrit + 1) % tailleFir;
            }
            double y = 0;
            for (size_t k = 0; k < tailleFir; ++k) y += fir[k] * passe[ecrit + k];
            sortie[i] = (float) y;
        }
    }

    //==========================================================================
    std::array<std::atomic<float>, nbParams> p;
    std::unique_ptr<FaustFusee> faust;
    FAUSTFLOAT *zType = nullptr, *zBoost = nullptr, *zVolume = nullptr;

    double fs = 48000, fso = 192000;
    int sur = 4;
    std::array<std::vector<Nombre>, 5> tampon;
    std::vector<double> fir, passe;
    size_t tailleFir = 128, ecrit = 0;

    std::array<Osc, nbOsc> osc;
    double maitre = 0, incMaitre = 0, juste = 0.5, envSync = 0;
    double lisse[6] {}, lissage = 0.01;
    double lfo = 0, lfoPhase = 0, pwmPhase = 0, vibPhase = 0, hasardNote = 0;
    uint32_t graine = 1;

    std::array<Note, maxNotes> tenues {};
    std::array<int, nbOsc> attribution { 60, 60, 60, 60, 60, 60, 60, 60 };
    int nbTenues = 0, noteCourante = 60, nbAttribuees = 1, attenteAttribution = 0;
    std::atomic<int> dernierNumero { 60 };
    int noteLancee = 60;
    bool porte = false, pedale = false, monteeA = false, monteeF = false, etaitArp = false, etaitLance = false;
    double envA = 0, envF = 0, velocite = 1, coefGlisse = 1;
    double pliage = 0, molette = 0, pression = 0;
    int silence = 1 << 30;

    double bpm = 120, ppq = 0, horloge = 0;
    bool lecture = false, arpActif = false, attendre = false;
    long long dernierPas = 0;
    int posArp = -1, sensArp = 1, posMotif = 0;
};

} // namespace fus
