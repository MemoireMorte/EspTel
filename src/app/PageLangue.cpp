#include "../config.h"

#include "../Pages/Charte.h"
#include "Pages.h"
#include "Reglages.h"

// P01 : la page s'adresse à quelqu'un dont on ne connaît pas encore la langue,
// donc tout y est écrit dans les trois langues à la fois.

namespace {

constexpr int kColChamp = 4;

}  // namespace

void PageLangue::entrer(pages::Moteur&) { _champ.configurer(kColChamp, charte::kRangeeInvite, 1, true); }

void PageLangue::dessiner(pages::Moteur& mo) {
  Minitel& m = mo.ecran();
  charte::bandeau(m, "LANGUAGE", nullptr);
  charte::texte(m, 4, 6, "Choisissez votre langue", charte::kLibelle);
  charte::texte(m, 4, 7, "Choose your language", charte::kLibelle);
  charte::texte(m, 4, 8, "Kies uw taal", charte::kLibelle);
  charte::choix(m, 11, '1', langue::nom(langue::Langue::Fr));
  charte::choix(m, 13, '2', langue::nom(langue::Langue::En));
  charte::choix(m, 15, '3', langue::nom(langue::Langue::Nl));
  charte::texte(m, 4, 18, "P50 : 7", charte::kLibelle);
  charte::filet(m, 21);
  charte::texte(m, 2, charte::kRangeeInvite, ">");
  _champ.dessiner(m);
  m.newXY(kColChamp + 2, charte::kRangeeInvite);
  m.attributs(charte::kValeur);
  m.print("1 2 3 + ");
  charte::touche(m, "ENVOI");
  m.newXY(2, charte::kRangeeRappel);
  m.attributs(charte::kLibelle);
  m.print("Aide Help Hulp ");
  charte::touche(m, "GUIDE");
}

void PageLangue::replacerCurseur(pages::Moteur& mo) { _champ.placerCurseur(mo.ecran()); }

bool PageLangue::touche(pages::Moteur& mo, const mio::Evenement& evt) {
  if (!evt.est(mio::Touche::Envoi)) return _champ.touche(mo.ecran(), evt) != pages::Champ::Resultat::Ignore;
  const int i = _champ.texte()[0] - '1';
  _champ.vider(&mo.ecran());
  if (i < 0 || i >= langue::kNombre) {
    mo.ecran().bip();
    replacerCurseur(mo);
    return true;
  }
  reglages::Valeurs v = reglages::lire();
  v.choixLangue = static_cast<langue::Langue>(i);
  reglages::enregistrer(v);
  DEBUG_UART.printf("[Reglages] langue choisie : %s\n", langue::code(v.choixLangue));
  mo.remplacer(pageMire);
  return true;
}

const char* PageLangue::aide() const {
  return "Tapez 1, 2 ou 3 puis ENVOI.\n"
         "Modifiable en P50, choix 7.\n"
         "\n"
         "Type 1, 2 or 3 then ENVOI.\n"
         "Can be changed in P50, choice 7.\n"
         "\n"
         "Typ 1, 2 of 3 en dan ENVOI.\n"
         "Te wijzigen in P50, keuze 7.";
}
