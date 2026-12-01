#pragma once

// Langue des pages du Minitel et du portail web : français (par défaut),
// anglais ou néerlandais. Choisie en P50 (choix 7) ou dans le portail,
// mémorisée avec les réglages (Reglages.cpp), appliquée tout de suite.
//
// Chaque texte est écrit sur place dans les trois langues :
//   charte::texte(m, 2, 6, tr("Effacer :", "Erase:", "Wissen:"));
// Les noms des touches (ENVOI, RETOUR, SOMMAIRE...) restent en français dans
// toutes les langues : ce sont ceux imprimés sur le clavier du Minitel.
// Le journal série reste en français, sauf les lignes du journal du portail
// (P52), qui suivent la langue choisie.

#include <stddef.h>
#include <stdint.h>

namespace langue {

enum class Langue : uint8_t { Fr = 0, En = 1, Nl = 2 };
constexpr int kNombre = 3;

Langue courante();
void choisir(Langue l);
Langue suivante(Langue l);  // Fr -> En -> Nl -> Fr
Langue depuisCode(const char* code, Langue defaut);  // "fr", "en", "nl"

const char* code(Langue l);  // "fr", "en", "nl" (NVS, portail, attribut lang du HTML)
const char* nom(Langue l);   // le nom de la langue dans cette langue : « Nederlands »

}  // namespace langue

// Le texte dans la langue courante.
inline const char* tr(const char* fr, const char* en, const char* nl) {
  switch (langue::courante()) {
    case langue::Langue::En: return en;
    case langue::Langue::Nl: return nl;
    default: return fr;
  }
}

// Texte d'un tableau { fr, en, nl } ; nullptr si le tableau commence par nullptr.
inline const char* tr(const char* const (&t)[3]) { return t[0] ? tr(t[0], t[1], t[2]) : nullptr; }

// Lettre de commande dans la langue courante (O/Y/J pour oui, par exemple).
inline char trLettre(char fr, char en, char nl) {
  switch (langue::courante()) {
    case langue::Langue::En: return en;
    case langue::Langue::Nl: return nl;
    default: return fr;
  }
}
