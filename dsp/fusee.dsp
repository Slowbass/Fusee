declare name "Fusee";
declare description "Filtre, saturation (Boost) et volume du synthe Fusee";
import("stdfaust.lib");

// Entrees, calculees a chaque echantillon par src/Moteur.h (frequence surechantillonnee) :
//   x   : oscillateurs
//   fc  : frequence de coupure en Hz (enveloppe, LFO et suivi de clavier compris)
//   res : resonance 0..1
//   env : enveloppe de volume 0..1

type   = nentry("type", 0, 0, 2, 1);      // 0 passe-bas, 1 passe-bande, 2 passe-haut
boost  = checkbox("boost") : si.smoo;
volume = hslider("volume", -6, -60, 6, 0.1) : ba.db2linear : si.smoo;

// Filtre a variable d'etat 12 dB/octave (integrateurs trapezoidaux, sans retard dans la boucle).
// L'amortissement devient legerement negatif en haut de la course : le filtre siffle tout seul.
// Il remonte avec l'amplitude, ce qui stabilise le sifflement comme dans un circuit reel.
filtre(x, fc, res) = (boucle ~ (_, _)) : (!, !, _)
with {
  g = tan(ma.PI * min(fc, 0.42 * ma.SR) / ma.SR);
  boucle(ic1, ic2) = 2 * bp - ic1, 2 * lp - ic2, sortie
  with {
    k  = 2 - 2.04 * res + 0.5 * res * min(ic1 * ic1, 6);
    hp = (x - (k + g) * ic1 - ic2) / (1 + g * (k + g));
    bp = g * hp + ic1;
    lp = g * bp + ic2;
    sortie = lp * poids(0) + bp * poids(1) * 1.4 + hp * poids(2);
  };
  poids(n) = (type == n) : si.smoo;
};

// Boost : saturation asymetrique (harmoniques paires et impaires) apres le filtre.
sature(x) = x * (1 - boost) + 0.72 * (ma.tanh(5 * x + 0.35) - ma.tanh(0.35)) * boost;

process(x, fc, res, env) = filtre(x, fc, res) : sature : fi.dcblockerat(12) : *(env) : *(volume * 0.6);
