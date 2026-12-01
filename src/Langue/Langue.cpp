#include "Langue.h"

#include <string.h>

namespace langue {

namespace {

Langue actuelle = Langue::Fr;

}  // namespace

Langue courante() { return actuelle; }

void choisir(Langue l) { actuelle = static_cast<uint8_t>(l) < kNombre ? l : Langue::Fr; }

Langue suivante(Langue l) { return static_cast<Langue>((static_cast<uint8_t>(l) + 1) % kNombre); }

const char* code(Langue l) {
  switch (l) {
    case Langue::En: return "en";
    case Langue::Nl: return "nl";
    default: return "fr";
  }
}

Langue depuisCode(const char* c, Langue defaut) {
  for (int i = 0; i < kNombre; ++i) {
    if (c && strcmp(c, code(static_cast<Langue>(i))) == 0) return static_cast<Langue>(i);
  }
  return defaut;
}

const char* nom(Langue l) {
  switch (l) {
    case Langue::En: return "English";
    case Langue::Nl: return "Nederlands";
    default: return "Français";
  }
}

}  // namespace langue
