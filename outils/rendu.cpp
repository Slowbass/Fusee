// Outil d'essai hors JUCE : joue un scénario dans le moteur de Fusee et écrit un WAV 16 bits.
// Usage : rendu sortie.wav scenario.txt [frequence]
// Lignes du scénario (temps en temps musicaux) :
//   tempo 125          duree 32
//   0 onde=0.7 coupure=0.4 ...
//   0 note 36 0.9 0.5      (numéro, vélocité, durée)
// Compilation : g++ -O2 -std=c++17 -I src -I generated outils/rendu.cpp -o rendu
#include "Moteur.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>

int main (int argc, char** argv)
{
    if (argc < 3) { std::cerr << "usage : rendu sortie.wav scenario.txt [frequence]\n"; return 1; }
    const int sr = argc > 3 ? std::stoi (argv[3]) : 48000;
    struct Evt { double t; int type; int i; float v; };     // 0 relâche, 1 réglage, 2 note
    std::vector<Evt> evts; double tempo = 120, duree = 16;
    std::ifstream sc (argv[2]); std::string ligne;
    while (std::getline (sc, ligne))
    {
        if (ligne.empty() || ligne[0] == '#') continue;
        std::istringstream ss (ligne); std::string mot; ss >> mot;
        if (mot == "tempo") { ss >> tempo; continue; }
        if (mot == "duree") { ss >> duree; continue; }
        const double t = std::stod (mot);
        while (ss >> mot)
        {
            if (mot == "note") { int n; float v; double d; ss >> n >> v >> d; evts.push_back ({ t, 2, n, v }); evts.push_back ({ t + d, 0, n, 0 }); continue; }
            const auto e = mot.find ('='); int i = 0;
            while (i < fus::nbParams && mot.substr (0, e) != fus::definitions()[(size_t) i].id) ++i;
            if (i == fus::nbParams) { std::cerr << "réglage inconnu : " << mot << "\n"; return 1; }
            evts.push_back ({ t, 1, i, std::stof (mot.substr (e + 1)) });
        }
    }
    std::stable_sort (evts.begin(), evts.end(), [] (auto& a, auto& b) { return a.t != b.t ? a.t < b.t : a.type < b.type; });

    fus::Moteur m;
    if (! m.zonesTrouvees()) { std::cerr << "commandes Faust introuvables\n"; return 1; }
    size_t k = 0;
    auto appliquer = [&] (const Evt& e) { if (e.type == 1) m.setParam (e.i, e.v); else if (e.type == 2) m.noteOn (e.i, e.v); else m.noteOff (e.i); };
    while (k < evts.size() && evts[k].t <= 0 && evts[k].type == 1) appliquer (evts[k++]);
    m.prepare (sr);
    const double parEch = tempo / 60.0 / sr;
    std::vector<float> x ((size_t) (duree / parEch));
    const auto debut = std::chrono::steady_clock::now();
    for (size_t pos = 0; pos < x.size();)
    {
        const double t = (double) pos * parEch;
        while (k < evts.size() && evts[k].t <= t + 1e-9) appliquer (evts[k++]);
        size_t n = std::min<size_t> (256, x.size() - pos);
        if (k < evts.size()) n = std::min (n, (size_t) std::max (1.0, std::ceil ((evts[k].t - t) / parEch - 1e-6)));
        m.setTempo (tempo, true, t);
        m.process (x.data() + pos, (int) n);
        pos += n;
    }
    const double cpu = std::chrono::duration<double> (std::chrono::steady_clock::now() - debut).count();

    double crete = 0, carre = 0; bool nan = false;
    std::vector<int16_t> d (x.size());
    for (size_t i = 0; i < x.size(); ++i)
    {
        if (! std::isfinite (x[i])) nan = true;
        crete = std::max (crete, (double) std::abs (x[i])); carre += x[i] * x[i];
        d[i] = (int16_t) std::lround (std::clamp (x[i], -1.0f, 1.0f) * 32767);
    }
    std::printf ("crete %.1f dBFS, moyenne %.1f dBFS, NaN : %s, charge %.1f %%\n", 20 * std::log10 (crete + 1e-9),
                 10 * std::log10 (carre / (double) x.size() + 1e-12), nan ? "OUI" : "non", 100 * cpu * sr / (double) x.size());
    std::ofstream o (argv[1], std::ios::binary);
    auto w32 = [&] (uint32_t v) { o.write ((char*) &v, 4); };
    auto w16 = [&] (uint16_t v) { o.write ((char*) &v, 2); };
    const auto taille = (uint32_t) (d.size() * 2);
    o << "RIFF"; w32 (36 + taille); o << "WAVEfmt "; w32 (16); w16 (1); w16 (1); w32 ((uint32_t) sr); w32 ((uint32_t) sr * 2); w16 (2); w16 (16);
    o << "data"; w32 (taille); o.write ((char*) d.data(), taille);
    return nan;
}
