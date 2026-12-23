#include "PluginEditor.h"

namespace
{
constexpr int largeurRef = 900, hauteurRef = 880;

const juce::Colour noir    { 0xff101114 };
const juce::Colour ambre   { 0xffe0a53a };
const juce::Colour blanc   { 0xffece8e0 };
const juce::Colour gris    { 0xff9a968e };

constexpr float pi = juce::MathConstants<float>::pi;
constexpr float angleDebut = pi * 7.0f / 6.0f, angleFin = pi * 17.0f / 6.0f;   // 7 h -> 5 h

juce::String u (const char* s) { return juce::String::fromUTF8 (s); }
juce::Font police (float h, bool gras = false) { return juce::Font (juce::FontOptions (h, gras ? juce::Font::bold : juce::Font::plain)); }

juce::Point<float> surCercle (juce::Point<float> c, float r, float v)
{
    const float a = angleDebut + v * (angleFin - angleDebut);
    return { c.x + r * std::sin (a), c.y - r * std::cos (a) };
}
void arc (juce::Graphics& g, juce::Point<float> c, float r, float de, float a, float epais)
{
    juce::Path p;
    p.addCentredArc (c.x, c.y, r, r, 0, angleDebut + de * (angleFin - angleDebut), angleDebut + a * (angleFin - angleDebut), true);
    g.strokePath (p, juce::PathStrokeType (epais));
}
void texteCentre (juce::Graphics& g, const juce::String& t, juce::Point<float> c, float largeur = 120, float h = 18)
{
    g.drawText (t, juce::Rectangle<float> (largeur, h).withCentre (c), juce::Justification::centred, false);
}

// Petits dessins de formes d'onde
void ondeScie (juce::Graphics& g, juce::Point<float> c, int n, float e = 1.6f)
{
    juce::Path p; const float l = 8, h = 11; float x = c.x - n * l / 2;
    p.startNewSubPath (x, c.y + h / 2);
    for (int i = 0; i < n; ++i, x += l) { p.lineTo (x + l, c.y - h / 2); p.lineTo (x + l, c.y + h / 2); }
    g.strokePath (p, juce::PathStrokeType (e));
}
void ondeCarree (juce::Graphics& g, juce::Point<float> c, float largeur, float e = 1.6f)
{
    juce::Path p; const float h = 11, x = c.x - 9;
    p.startNewSubPath (x, c.y + h / 2); p.lineTo (x + 4, c.y + h / 2); p.lineTo (x + 4, c.y - h / 2);
    p.lineTo (x + 4 + largeur, c.y - h / 2); p.lineTo (x + 4 + largeur, c.y + h / 2); p.lineTo (x + 18, c.y + h / 2);
    g.strokePath (p, juce::PathStrokeType (e));
}

constexpr int cote = 150;               // zone d'un bouton rotatif
constexpr float rayon = 38.0f;
const juce::Point<float> centre { cote / 2.0f, 62.0f };
}

//==============================================================================
FuseeEditor::Bouton::Bouton (FuseeProcessor& pr, int i, juce::String t)
    : juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox),
      proc (pr), index (i), titre (std::move (t)), lien (pr.parametre (i), *this)
{
    setRotaryParameters (angleDebut, angleFin, true);
    setMouseDragSensitivity (240);
    const auto& d = fus::definitions()[(size_t) i];
    setDoubleClickReturnValue (true, d.init);
    setSize (cote, cote);
    rafraichir();
}

void FuseeEditor::Bouton::rafraichir()
{
    // le texte peut dépendre d'un autre réglage (forme d'onde, cible, synchro)
    const auto t = proc.parametre (index).getCurrentValueAsText();
    if (t != texte) { texte = t; repaint(); }
    if (index == fus::pProfondeur)
    {
        const auto n = u (proc.getMoteur().getParam (fus::pCible) > 1.5f ? "\xc3\x89tendue" : "Profondeur");
        if (n != titre) { titre = n; repaint(); }
    }
}

bool FuseeEditor::Bouton::hitTest (int x, int y)
{
    return centre.getDistanceFrom ({ (float) x, (float) y }) < rayon + 8;
}

void FuseeEditor::Bouton::paint (juce::Graphics& g)
{
    const float v = (float) valueToProportionOfLength (getValue());
    auto disque = juce::Rectangle<float> (rayon * 2, rayon * 2).withCentre (centre);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillEllipse (disque.translated (0, 3).expanded (1));
    g.setGradientFill ({ juce::Colour (0xff45474d), centre.x, disque.getY(), juce::Colour (0xff1d1e22), centre.x, disque.getBottom(), false });
    g.fillEllipse (disque);
    g.setColour (juce::Colour (0xff2b2c31));
    g.fillEllipse (disque.reduced (5));
    g.setColour (ambre);
    g.fillEllipse (juce::Rectangle<float> (8, 8).withCentre (surCercle (centre, rayon - 10, v)));

    g.setColour (blanc);
    g.setFont (police (15.0f, true));
    texteCentre (g, titre, { centre.x, 121 }, cote);
    g.setColour (ambre);
    g.setFont (police (13.5f));
    g.drawFittedText (texte, 4, 131, cote - 8, 17, juce::Justification::centred, 1, 0.8f);
}

//==============================================================================
FuseeEditor::Levier::Levier (FuseeProcessor& pr, int i, juce::String t, bool h, juce::StringArray e, std::vector<int> v)
    : titre (std::move (t)), horizontal (h), etiquettes (std::move (e)), valeurs (std::move (v)),
      lien (pr.parametre (i), [this] (float x) { valeur = (int) std::lround (x); repaint(); })
{
    setSize (horizontal ? 140 : 100, horizontal ? 80 : 150);
    lien.sendInitialUpdate();
}

juce::Point<float> FuseeEditor::Levier::position (int i) const
{
    const float f = (float) i / (float) (valeurs.size() - 1) - 0.5f;
    return horizontal ? juce::Point<float> (70.0f + f * 92.0f, 40.0f) : juce::Point<float> (32.0f, 66.0f + f * 84.0f);
}

void FuseeEditor::Levier::paint (juce::Graphics& g)
{
    const auto milieu = horizontal ? juce::Point<float> (70, 40) : juce::Point<float> (32, 66);
    auto fente = horizontal ? juce::Rectangle<float> (74, 24) : juce::Rectangle<float> (24, 74);
    fente = fente.withCentre (milieu);
    g.setColour (juce::Colour (0xff050506)); g.fillRoundedRectangle (fente, 12);
    g.setColour (juce::Colour (0xff34363c)); g.drawRoundedRectangle (fente, 12, 1.2f);

    int choisi = 0;
    for (size_t i = 0; i < valeurs.size(); ++i) if (valeurs[i] == valeur) choisi = (int) i;

    // levier métallique, du pivot vers la position choisie
    const auto bout = milieu + (position (choisi) - milieu) * 0.62f;
    g.setGradientFill (horizontal ? juce::ColourGradient (juce::Colour (0xffd8d8d8), 0, milieu.y - 8, juce::Colour (0xff6d6d70), 0, milieu.y + 8, false)
                                  : juce::ColourGradient (juce::Colour (0xffd8d8d8), milieu.x - 8, 0, juce::Colour (0xff6d6d70), milieu.x + 8, 0, false));
    juce::Path tige; tige.startNewSubPath (milieu); tige.lineTo (bout + juce::Point<float> (0.01f, 0.01f));
    g.strokePath (tige, juce::PathStrokeType (14, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setGradientFill ({ juce::Colour (0xffffffff), bout.x - 6, bout.y - 6, juce::Colour (0xff97979b), bout.x + 7, bout.y + 7, false });
    g.fillEllipse (juce::Rectangle<float> (17, 17).withCentre (bout));

    g.setFont (police (13.0f, true));
    for (int i = 0; i < etiquettes.size(); ++i)
    {
        const auto p = position (i);
        g.setColour (i == choisi ? ambre : gris);
        if (horizontal) texteCentre (g, etiquettes[i], { p.x, 14 }, 50);
        else if (etiquettes[i] == "~scie")  ondeScie (g, { 68, p.y }, 2);
        else if (etiquettes[i] == "~carre") ondeCarree (g, { 68, p.y }, 8);
        else g.drawFittedText (etiquettes[i], 53, (int) p.y - 15, 47, 30, juce::Justification::centredLeft, 2, 0.8f);
    }
    g.setColour (blanc);
    g.setFont (police (15.0f, true));
    texteCentre (g, titre, { horizontal ? 70.0f : 40.0f, horizontal ? 68.0f : 131.0f }, horizontal ? 140.0f : 80.0f);
}

void FuseeEditor::Levier::mouseDown (const juce::MouseEvent& e)
{
    int proche = 0;
    for (int i = 1; i < (int) valeurs.size(); ++i)
    {
        const auto a = position (i), b = position (proche);
        const float da = horizontal ? std::abs (a.x - e.position.x) : std::abs (a.y - e.position.y);
        const float db = horizontal ? std::abs (b.x - e.position.x) : std::abs (b.y - e.position.y);
        if (da < db) proche = i;
    }
    // sur un inverseur à deux positions, un clic n'importe où bascule
    const int nouvelle = valeurs.size() == 2 ? (valeurs[0] == valeur ? valeurs[1] : valeurs[0]) : valeurs[(size_t) proche];
    lien.setValueAsCompleteGesture ((float) nouvelle);
}

//==============================================================================
FuseeEditor::Poussoir::Poussoir (FuseeProcessor& pr)
    : lien (pr.parametre (fus::pLancer), [this] (float v) { appuye = v > 0.5f; repaint(); })
{
    setTooltip (u ("Rejoue la dernière note tant que tu appuies"));
    setSize (90, 110);
    lien.sendInitialUpdate();
}
void FuseeEditor::Poussoir::paint (juce::Graphics& g)
{
    auto cadre = juce::Rectangle<float> (58, 58).withCentre ({ 45, 42 });
    g.setColour (blanc); g.drawRoundedRectangle (cadre, 5, 1.6f);
    auto t = cadre.reduced (appuye ? 13.0f : 11.0f);
    g.setColour (juce::Colour (0xff5a4316).interpolatedWith (juce::Colour (0xffffc95a), juce::jmax (lumiere, appuye ? 1.0f : 0.0f)));
    g.fillRoundedRectangle (t, 4);
    g.setColour (juce::Colours::white.withAlpha (0.25f)); g.drawRoundedRectangle (t.reduced (2), 3, 1.2f);
    g.setColour (blanc); g.setFont (police (15.0f, true));
    texteCentre (g, "Lancer", { 45, 91 }, 90);
}
void FuseeEditor::Poussoir::mouseDown (const juce::MouseEvent&) { lien.beginGesture(); lien.setValueAsPartOfGesture (1); }
void FuseeEditor::Poussoir::mouseUp (const juce::MouseEvent&)   { lien.setValueAsPartOfGesture (0); lien.endGesture(); }

//==============================================================================
FuseeEditor::Facade::Facade (FuseeProcessor& pr) : proc (pr), lancer (pr)
{
    setSize (largeurRef, hauteurRef);
    auto bouton = [&] (int i, const char* titre, int cx, int cy, const char* bulle)
    {
        auto* b = boutons.add (new Bouton (pr, i, u (titre)));
        b->setTooltip (u (bulle));
        b->setTopLeftPosition (cx - (int) centre.x, cy - (int) centre.y);
        addAndMakeVisible (b);
    };
    auto levier = [&] (int i, const char* titre, bool h, juce::StringArray e, std::vector<int> v, int x, int y, const char* bulle)
    {
        auto* l = leviers.add (new Levier (pr, i, u (titre), h, std::move (e), std::move (v)));
        l->setTooltip (u (bulle));
        l->setTopLeftPosition (x, y);
        addAndMakeVisible (l);
    };

    bouton (fus::pVolume, "Volume", 120, 120, "Volume de sortie");

    levier (fus::pForme, "Forme", false, { "~carre", "~scie" }, { 1, 0 }, 340, 200, "Onde carrée ou dents-de-scie");
    bouton (fus::pOnde, "Onde", 510, 270, "Scie : à gauche, synchro (son qui se déchire) ; au centre, 1 dent ; à droite, jusqu'à 8 dents.\nCarré : largeur d'impulsion, puis modulation de largeur");
    bouton (fus::pAccord, "Accord", 665, 270, "À gauche : désaccord. Au centre : juste. À droite : intervalles et accords.\nEn synchro : hauteur de départ de la déchirure");
    bouton (fus::pGlisse, "Glissé", 805, 270, "Durée du glissé entre deux notes liées");

    levier (fus::pType, "Type", true, { "Bas", "Bande", "Haut" }, { 0, 1, 2 }, 318, 432, "Passe-bas, passe-bande ou passe-haut");
    levier (fus::pSuivi, "Suivi clavier", true, { "Non", "50 %", "100 %" }, { 0, 1, 2 }, 318, 522, "Le filtre s'ouvre en montant dans l'aigu");
    bouton (fus::pCoupure, "Coupure", 510, 495, "Fréquence du filtre");
    bouton (fus::pResonance, "Résonance", 665, 495, "À fond, le filtre siffle tout seul");
    bouton (fus::pModEnv, "Mod. env.", 805, 495, "Ouverture du filtre par l'enveloppe ; dépend de la force de frappe");

    levier (fus::pBoost, "Boost", false, { "Oui", "Non" }, { 1, 0 }, 348, 686, "Saturation après le filtre");
    levier (fus::pMaintien, "Maintien", false, { "Oui", "Non" }, { 1, 0 }, 448, 686, "Le son tient tant que la note est tenue");
    levier (fus::pRelachement, "Relâch.", false, { "Oui", "Non" }, { 1, 0 }, 532, 686, "Au relâchement : extinction à la vitesse de Chute, ou coupure nette");
    bouton (fus::pAttaque, "Attaque", 678, 746, "Durée de montée du volume et du filtre");
    bouton (fus::pChute, "Chute", 805, 746, "Durée de descente (et de relâchement)");
    lancer.setTopLeftPosition (205, 78);

    bouton (fus::pProfondeur, "Profondeur", 105, 495, "LFO : profondeur. Arpège : 1 à 4 octaves à gauche, 8 motifs rythmiques à droite");
    levier (fus::pCible, "Cible", false, { "Hauteur", "Filtre", u ("Arpège") }, { 0, 1, 2 }, 195, 430, "Ce que pilote la section : hauteur, filtre ou arpégiateur");
    bouton (fus::pVitesse, "Vitesse", 105, 712, "Vitesse du LFO ou de l'arpège. LFO à zéro : valeur au hasard à chaque note");
    levier (fus::pFormeLfo, "Forme", false, { "", "", "" }, { 2, 1, 0 }, 195, 572, "LFO : carré, triangle, dent descendante.\nArpège : montant, alterné, au hasard");
    levier (fus::pSynchro, "Tempo", false, { "Cubase", "Libre" }, { 1, 0 }, 195, 706, "Vitesse calée sur le tempo de Cubase, ou libre");
    addAndMakeVisible (lancer);
}

void FuseeEditor::Facade::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.fillAll (juce::Colour (0xff060607));
    g.setGradientFill ({ juce::Colour (0xff1b1c20), 0, 0, noir, 0, r.getBottom(), false });
    g.fillRoundedRectangle (r.reduced (6), 26);
    g.setColour (juce::Colour (0xff34363c));
    g.drawRoundedRectangle (r.reduced (6), 26, 1.5f);

    for (auto p : { juce::Point<float> (34, 34), { 866, 34 }, { 34, 846 }, { 866, 846 } })
    {
        g.setGradientFill ({ juce::Colour (0xff6a6a6e), p.x - 7, p.y - 7, juce::Colour (0xff222226), p.x + 7, p.y + 7, false });
        g.fillEllipse (juce::Rectangle<float> (20, 20).withCentre (p));
        g.setColour (juce::Colours::black);
        juce::Path h; h.addPolygon (p, 6, 5, 0.3f); g.fillPath (h);
    }

    // titre
    g.setColour (ambre);
    g.setFont (police (74.0f, true).withExtraKerningFactor (0.04f));
    g.drawText (u ("FUS\xc3\x89" "E"), 470, 44, 366, 76, juce::Justification::centredRight, false);
    g.setFont (police (19.0f, true).withExtraKerningFactor (0.22f));
    g.drawText (u ("SYNTH\xc3\x89TISEUR"), 470, 116, 366, 24, juce::Justification::centredRight, false);

    // petite fusée au décollage
    {
        juce::Graphics::ScopedSaveState s (g);
        g.addTransform (juce::AffineTransform::rotation (0.5f).translated (365, 92));
        juce::Path corps; corps.startNewSubPath (0, -52); corps.cubicTo (24, -28, 22, 10, 13, 30); corps.lineTo (-13, 30); corps.cubicTo (-22, 10, -24, -28, 0, -52); corps.closeSubPath();
        juce::Path ailes; ailes.startNewSubPath (17, 4); ailes.lineTo (33, 34); ailes.lineTo (13, 28); ailes.closeSubPath();
        ailes.startNewSubPath (-17, 4); ailes.lineTo (-33, 34); ailes.lineTo (-13, 28); ailes.closeSubPath();
        juce::Path flamme; flamme.startNewSubPath (-9, 35); flamme.quadraticTo (-10, 52, 0, 72); flamme.quadraticTo (10, 52, 9, 35); flamme.closeSubPath();
        g.setColour (blanc); g.strokePath (corps, juce::PathStrokeType (2.6f));
        g.drawEllipse (-8, -20, 16, 16, 2.4f);
        g.setColour (ambre); g.fillPath (ailes); g.fillPath (flamme);
    }

    // cadres de sections
    auto section = [&] (float x1, float x2, float y, const char* nom, float cx)
    {
        g.setColour (ambre); g.fillRect (x1, y - 1, x2 - x1, 2.0f);
        auto b = juce::Rectangle<float> (120, 22).withCentre ({ cx, y });
        g.fillRect (b);
        g.setColour (noir); g.setFont (police (16.0f, true));
        g.drawText (u (nom), b, juce::Justification::centred, false);
    };
    g.setColour (blanc.withAlpha (0.8f));
    g.fillRect (308.0f, 176.0f, 1.5f, 662.0f);
    g.fillRect (872.0f, 176.0f, 1.5f, 662.0f);
    g.fillRect (26.0f, 402.0f, 1.5f, 436.0f);
    section (318, 862, 176, "OSCILLATEUR", 590);
    section (318, 862, 402, "FILTRE", 590);
    section (448, 862, 640, "ENVELOPPE", 655);
    section (34, 300, 402, "LFO / ARP\xc3\x88GE", 167);

    g.setColour (ambre);
    g.drawRoundedRectangle (328, 640, 108, 200, 5, 1.6f);

    // graduations
    for (auto* b : boutons)
    {
        const auto c = b->getPosition().toFloat() + centre;
        if (b->index == fus::pOnde || b->index == fus::pAccord) continue;
        g.setColour (blanc.withAlpha (0.85f));
        for (int i = 0; i <= 20; ++i)
        {
            const float v = (float) i / 20.0f;
            g.drawLine ({ surCercle (c, rayon + 6, v), surCercle (c, rayon + (i % 10 == 0 ? 16.0f : 12.0f), v) }, 1.3f);
        }
    }

    const bool scie = proc.getMoteur().getParam (fus::pForme) < 0.5f;
    const float eteint = 0.32f;
    const juce::Point<float> o { 510, 270 }, a { 665, 270 };
    {   // Onde : anneau intérieur (scie), anneau extérieur (carré)
        g.setColour (ambre.withAlpha (scie ? 1.0f : eteint));
        arc (g, o, rayon + 9, 0, 0.46f, 1.6f);
        g.setFont (police (11.5f, true));
        g.setColour (blanc.withAlpha (scie ? 1.0f : eteint));
        for (int i = 0; i < 8; ++i) { const float v = 0.54f + (float) i * 0.46f / 7.0f; arc (g, o, rayon + 9, v, juce::jmin (1.0f, v + 0.035f), 1.8f); }
        g.setColour (blanc.withAlpha (scie ? eteint : 1.0f));
        arc (g, o, rayon + 17, 0, 1, 1.4f);
        ondeCarree (g, { o.x, o.y - rayon - 28 }, 8);
        ondeCarree (g, surCercle (o, rayon + 31, 0.17f), 4);
        const auto pw = surCercle (o, rayon + 36, 0.81f);
        g.setFont (police (12.0f, true)); texteCentre (g, "PWM", pw, 40);
        g.setColour (ambre.withAlpha (scie ? 1.0f : eteint));
        texteCentre (g, "synchro", { o.x - 47, o.y + 53 }, 60, 14);
        g.setColour (blanc.withAlpha (scie ? 1.0f : eteint));
        texteCentre (g, "8", { o.x + 35, o.y + 53 }, 20, 14);
    }
    {   // Accord
        g.setColour (blanc.withAlpha (0.9f));
        g.drawLine ({ surCercle (a, rayon + 6, 0.5f), surCercle (a, rayon + 18, 0.5f) }, 1.8f);
        for (int i = 0; i < 15; ++i) for (float cote2 : { 0.0f, 0.54f })
            { const float v = cote2 + (float) i * 0.46f / 14.0f; g.fillEllipse (juce::Rectangle<float> (2.6f, 2.6f).withCentre (surCercle (a, rayon + 11, v))); }
        g.setFont (police (12.0f, true));
        texteCentre (g, u ("désaccord"), { a.x - 60, a.y + 53 }, 66, 14);
        texteCentre (g, "accords", { a.x + 54, a.y + 53 }, 60, 14);
    }

    // formes du LFO et sens de l'arpège : seule la colonne utile est allumée
    const bool arp = proc.getMoteur().getParam (fus::pCible) > 1.5f;
    const float x = 250;
    const float ys[3] { 572 + 24, 572 + 66, 572 + 108 };
    g.setColour (blanc.withAlpha (arp ? eteint : 1.0f));
    ondeCarree (g, { x, ys[0] }, 8);
    { juce::Path t; t.startNewSubPath (x - 9, ys[1] + 5); t.lineTo (x, ys[1] - 5); t.lineTo (x + 9, ys[1] + 5); g.strokePath (t, juce::PathStrokeType (1.6f)); }
    { juce::Path t; t.startNewSubPath (x - 6, ys[2] + 5); t.lineTo (x - 6, ys[2] - 6); t.lineTo (x + 6, ys[2] + 5); g.strokePath (t, juce::PathStrokeType (1.6f)); }
    g.setColour (ambre.withAlpha (arp ? 1.0f : eteint));
    g.drawArrow ({ x + 28, ys[0] + 9, x + 28, ys[0] - 9 }, 1.8f, 8, 7);
    g.drawArrow ({ x + 28, ys[1], x + 28, ys[1] - 10 }, 1.8f, 8, 6);
    g.drawArrow ({ x + 28, ys[1], x + 28, ys[1] + 10 }, 1.8f, 8, 6);
    g.setFont (police (17.0f, true)); texteCentre (g, "?", { x + 28, ys[2] }, 20, 20);

    // légende des positions de Profondeur en mode arpège
    if (arp)
    {
        g.setFont (police (11.0f, true));
        texteCentre (g, "octaves", { 50, 495 + 53 }, 50, 13);
        texteCentre (g, "motifs", { 157, 495 + 53 }, 46, 13);
    }

    // témoin du LFO
    const juce::Point<float> t { 105, 646 };
    g.setColour (juce::Colour (0xff4a3510).interpolatedWith (juce::Colour (0xffffc95a), led));
    g.fillEllipse (juce::Rectangle<float> (12, 12).withCentre (t));
    g.setColour (juce::Colour (0xff6a6a6e)); g.drawEllipse (juce::Rectangle<float> (14, 14).withCentre (t), 1.4f);
}

//==============================================================================
FuseeEditor::FuseeEditor (FuseeProcessor& pr) : AudioProcessorEditor (pr), proc (pr), facade (pr)
{
    addAndMakeVisible (facade);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) largeurRef / hauteurRef);
    setResizeLimits (450, 440, 1800, 1760);
    setSize (juce::roundToInt (largeurRef * 0.8), juce::roundToInt (hauteurRef * 0.8));
    startTimerHz (30);
}
FuseeEditor::~FuseeEditor() { stopTimer(); }

void FuseeEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colours::black); }

void FuseeEditor::resized()
{
    facade.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) largeurRef));
}

void FuseeEditor::timerCallback()
{
    proc.lireParametres();
    for (auto* b : facade.boutons) b->rafraichir();

    auto& m = proc.getMoteur();
    const float led = juce::jlimit (0.0f, 1.0f, m.temoinLfo.load());
    if (std::abs (led - facade.led) > 0.02f) { facade.led = led; facade.repaint (92, 633, 26, 26); }
    const float note = juce::jlimit (0.0f, 1.0f, m.temoinNote.load());
    if (std::abs (note - facade.lancer.lumiere) > 0.02f) { facade.lancer.lumiere = note; facade.lancer.repaint(); }

    // légendes allumées ou éteintes selon la forme d'onde et la cible
    const int etat = (int) m.getParam (fus::pForme) + 10 * (int) m.getParam (fus::pCible);
    if (etat != etatLegendes) { etatLegendes = etat; facade.repaint(); }
}
