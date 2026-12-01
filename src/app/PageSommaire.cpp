#include "../config.h"

#include "../Pages/Charte.h"
#include "Pages.h"
#include "Vdt.h"

namespace {

constexpr int kColChamp = 18;
constexpr uint8_t kLongueurCode = 8;  // code service : 8 caractères au plus (plan, §9)

}  // namespace

void PageSommaire::entrer(pages::Moteur&) {
  _champ.configurer(kColChamp, charte::kRangeeInvite, kLongueurCode, true);
}

void PageSommaire::dessiner(pages::Moteur& mo) {
  Minitel& m = mo.ecran();
  charte::bandeau(m, tr("SOMMAIRE", "MAIN MENU", "HOOFDMENU"));

  charte::choix(m, 6, '1', tr("Annuaire des services", "Service directory", "Dienstengids"));
  charte::choix(m, 8, '2', tr("Connexion directe", "Direct connection", "Directe verbinding"));
  charte::choix(m, 10, '3', tr("Réseau WiFi", "WiFi network", "WiFi-netwerk"));
  charte::choix(m, 12, '4', tr("Paramètres", "Settings", "Instellingen"));
  charte::choix(m, 14, '5', tr("Informations", "Information", "Informatie"));

  charte::texte(m, 2, 17, tr("Ou tapez le code d'un service", "Or type the code of a service", "Of typ de code van een dienst"),
                charte::kLibelle);
  m.newXY(2, 18);
  m.attributs(charte::kLibelle);
  m.print(tr("puis ", "then ", "dan "));
  charte::touche(m, "CONNEXION/FIN");

  charte::filet(m, 21);
  charte::texte(m, 2, charte::kRangeeInvite, tr("Choix ou code :", "Choice or code:", "Keuze of code:"));
  _champ.dessiner(m);
  m.newXY(kColChamp + kLongueurCode + 1, charte::kRangeeInvite);
  m.attributs(charte::kValeur);
  m.print(tr("puis ", "then ", "dan "));
  charte::touche(m, "ENVOI");

  m.newXY(2, charte::kRangeeRappel);
  m.attributs(charte::kLibelle);
  m.print(tr("Aide ", "Help ", "Hulp "));
  charte::touche(m, "GUIDE");
}

void PageSommaire::replacerCurseur(pages::Moteur& mo) { _champ.placerCurseur(mo.ecran()); }

bool PageSommaire::touche(pages::Moteur& mo, const mio::Evenement& evt) {
  if (evt.est(mio::Touche::Envoi)) {
    valider(mo, false);
    return true;
  }
  if (evt.est(mio::Touche::ConnexionFin)) {
    valider(mo, true);
    return true;
  }
  // ANNULATION sur champ vide : rien à abandonner au Sommaire.
  return _champ.touche(mo.ecran(), evt) != pages::Champ::Resultat::Ignore;
}

void PageSommaire::valider(pages::Moteur& mo, bool connexion) {
  if (_champ.vide()) {
    mo.ecran().bip();
    return;
  }
  const char* saisie = _champ.texte();
  const bool chiffre = _champ.taille() == 1 && saisie[0] >= '1' && saisie[0] <= '5';

  if (chiffre && !connexion) {
    const char rubrique = saisie[0];
    _champ.vider(&mo.ecran());
    switch (rubrique) {
      case '1':
        mo.aller(pageAnnuaire);
        return;
      case '2':
        mo.aller(pageDirecte);
        return;
      case '5':
        mo.aller(pageInfos);
        return;
      case '3':
        mo.aller(pageWifi);
        return;
      default:
        mo.aller(pageParametres);
        return;
    }
  }

  // Un code service, comme sur le Kiosque : on cherche dans l'annuaire.
  const int i = annuaire::chercher(saisie);
  if (i < 0 && vdt::existe(saisie)) {
    // Pas de service à ce nom, mais une page locale (fichier .vdt).
    pageVdt.choisir(saisie);
    _champ.vider(&mo.ecran());
    mo.aller(pageVdt);
    return;
  }
  _champ.vider(&mo.ecran());
  if (i < 0) {
    mo.message(tr("Code inconnu", "Unknown code", "Onbekende code"));
    return;
  }
  appeler(mo, annuaire::fiche(i), i);
}

const char* PageSommaire::aide() const {
  return tr("Tapez le numéro d'une rubrique,\n"
            "puis ENVOI.\n"
            "\n"
            "Ou tapez le code d'un service\n"
            "(TEASER par exemple), puis\n"
            "CONNEXION/FIN : l'appel part.\n"
            "Les codes sont ceux de l'annuaire\n"
            "(rubrique 1), ou ceux des pages\n"
            "locales déposées par le portail.\n"
            "\n"
            "CORRECTION efface un caractère,\n"
            "ANNULATION efface le champ.\n"
            "\n"
            "SOMMAIRE ramène ici depuis\n"
            "n'importe quelle page.",
            "Type the number of a section,\n"
            "then ENVOI.\n"
            "\n"
            "Or type the code of a service\n"
            "(TEASER for example), then\n"
            "CONNEXION/FIN: the call starts.\n"
            "Codes are those of the directory\n"
            "(section 1), or those of local\n"
            "pages sent through the portal.\n"
            "\n"
            "CORRECTION erases a character,\n"
            "ANNULATION clears the field.\n"
            "\n"
            "SOMMAIRE brings you back here\n"
            "from any page.",
            "Typ het nummer van een rubriek,\n"
            "dan ENVOI.\n"
            "\n"
            "Of typ de code van een dienst\n"
            "(bijvoorbeeld TEASER), dan\n"
            "CONNEXION/FIN: de oproep start.\n"
            "De codes zijn die van de gids\n"
            "(rubriek 1), of die van lokale\n"
            "pagina's uit het portaal.\n"
            "\n"
            "CORRECTION wist een teken,\n"
            "ANNULATION wist het veld.\n"
            "\n"
            "SOMMAIRE brengt u hier terug\n"
            "vanaf elke pagina.");
}
