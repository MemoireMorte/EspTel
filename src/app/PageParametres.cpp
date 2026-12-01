#include "../config.h"

#include "../Pages/Charte.h"
#include "Annuaire.h"
#include "Cles.h"
#include "Hotes.h"
#include "Pages.h"
#include "Reglages.h"
#include "Reseau.h"
#include "Vdt.h"

namespace {

constexpr int kColChamp = 10;
constexpr int kColValeur = 30;
constexpr int kRangeePremier = 6;  // un réglage toutes les deux rangées

// Valeurs proposées, dans l'ordre où ENVOI les fait défiler.
const uint8_t kMire[] = {3, 8, 15, 30};
const uint8_t kFin[] = {5, 15, 30, 0};
const uint16_t kVitesses[] = {0, 1200, 4800, 9600};

template <typename T, size_t N>
T suivant(const T (&valeurs)[N], T courant) {
  for (size_t i = 0; i < N; ++i) {
    if (valeurs[i] == courant) return valeurs[(i + 1) % N];
  }
  return valeurs[0];
}

void valeurReglage(int i, char* t, size_t n) {
  const reglages::Valeurs& v = reglages::lire();
  switch (i) {
    case 0: strlcpy(t, v.bruit ? tr("oui", "yes", "ja") : tr("non", "no", "nee"), n); break;
    case 1: strlcpy(t, v.cout ? tr("oui", "yes", "ja") : tr("non", "no", "nee"), n); break;
    case 2: snprintf(t, n, "%u s", v.mireS); break;
    case 3:
      if (v.finS) snprintf(t, n, "%u s", v.finS);
      else strlcpy(t, tr("jamais", "never", "nooit"), n);
      break;
    case 4:
      if (v.vitesse) snprintf(t, n, "%u", v.vitesse);
      else strlcpy(t, "auto", n);
      break;
    case 5: strlcpy(t, langue::nom(langue::courante()), n); break;
  }
}

// Les cinq réglages numérotés 1 à 5, puis la langue (choix 7), une rangée à part.
constexpr int kNbReglages = 5;
constexpr int kLangue = 5;
constexpr int kRangeeLangue = 18;
const char* libelle(int i) {
  switch (i) {
    case 0: return tr("Bruit de connexion", "Connection sound", "Verbindingsgeluid");
    case 1: return tr("Coût en fin d'appel", "Cost after a call", "Kosten na afloop");
    case 2: return tr("Délai de la mire", "Welcome screen", "Startscherm");
    case 3: return tr("Retour après la fin", "Return after call", "Terug na afloop");
    case 4: return tr("Vitesse du Minitel", "Minitel speed", "Snelheid Minitel");
    default: return tr("Langue", "Language", "Taal");
  }
}

int rangee(int i) { return i == kLangue ? kRangeeLangue : kRangeePremier + 2 * i; }

// Une invite commune aux deux pages : "Choix : .  puis ENVOI".
void invite(Minitel& m, pages::Champ& champ) {
  charte::filet(m, 21);
  charte::texte(m, 2, charte::kRangeeInvite, tr("Choix :", "Choice:", "Keuze:"));
  champ.dessiner(m);
  m.newXY(kColChamp + 2, charte::kRangeeInvite);
  m.attributs(charte::kValeur);
  m.print(tr("puis ", "then ", "dan "));
  charte::touche(m, "ENVOI");
  charte::rappel(m);
}

}  // namespace

// ------------------------------------------------------------------ P50

void PageParametres::entrer(pages::Moteur&) { _champ.configurer(kColChamp, charte::kRangeeInvite, 1, true); }

void PageParametres::dessiner(pages::Moteur& mo) {
  Minitel& m = mo.ecran();
  charte::bandeau(m, tr("PARAMETRES", "SETTINGS", "INSTELLINGEN"));
  for (int i = 0; i < kNbReglages; ++i) {
    charte::choix(m, rangee(i), char('1' + i), libelle(i));
    dessinerValeur(mo, i);
  }
  charte::texte(m, 8, kRangeePremier + 2 * 4 + 1, tr("au prochain démarrage", "at next start-up", "bij volgende start"),
                charte::kLibelle);
  charte::choix(m, 16, '6', tr("Portail web et mise à jour", "Web portal and update", "Webportaal en update"));
  charte::choix(m, kRangeeLangue, '7', libelle(kLangue));
  dessinerValeur(mo, kLangue);
  charte::choix(m, 20, '9', tr("Réinitialisation", "Reset", "Fabrieksinstellingen"));
  invite(m, _champ);
}

void PageParametres::dessinerValeur(pages::Moteur& mo, int i) {
  Minitel& m = mo.ecran();
  char t[12];
  valeurReglage(i, t, sizeof(t));
  m.newXY(kColValeur, rangee(i));
  m.attributs(CARACTERE_VERT);
  m.print(t);
  m.cancel();  // efface la fin d'une valeur plus longue ("jamais" -> "5 s")
}

void PageParametres::replacerCurseur(pages::Moteur& mo) { _champ.placerCurseur(mo.ecran()); }

bool PageParametres::touche(pages::Moteur& mo, const mio::Evenement& evt) {
  if (!evt.est(mio::Touche::Envoi)) return _champ.touche(mo.ecran(), evt) != pages::Champ::Resultat::Ignore;
  const char c = _champ.texte()[0];
  _champ.vider(&mo.ecran());
  if (c == '9') {
    mo.aller(pageReinitialisation);
    return true;
  }
  if (c == '6') {
    mo.aller(pagePortail);
    return true;
  }
  if (c == '7') {
    // Toute la page change de langue, et la rangée 0 avec elle.
    reglages::Valeurs v = reglages::lire();
    v.choixLangue = langue::suivante(v.choixLangue);
    reglages::enregistrer(v);
    mo.reafficher();
    return true;
  }
  const int i = c - '1';
  if (i < 0 || i >= kNbReglages) {
    mo.ecran().bip();
    return true;
  }
  reglages::Valeurs v = reglages::lire();
  switch (i) {
    case 0: v.bruit = !v.bruit; break;
    case 1: v.cout = !v.cout; break;
    case 2: v.mireS = suivant(kMire, v.mireS); break;
    case 3: v.finS = suivant(kFin, v.finS); break;
    case 4:
      v.vitesse = suivant(kVitesses, v.vitesse);
      // Le Minitel 1 reste à 1200 bauds quoi qu'on demande : on le dit.
      if (v.vitesse > 1200 && mo.io().identite().valide && mo.io().identite().estMinitel1()) {
        mo.message(tr("Ce Minitel reste à 1200 bauds", "This Minitel stays at 1200 baud",
                      "Deze Minitel blijft op 1200 baud"), false);
      }
      break;
  }
  reglages::enregistrer(v);
  dessinerValeur(mo, i);
  replacerCurseur(mo);
  return true;
}

const char* PageParametres::aide() const {
  return tr("Tapez le numéro d'un réglage\n"
            "puis ENVOI : sa valeur passe à\n"
            "la suivante, et reste mémorisée.\n"
            "\n"
            "1 deux bips au début d'un appel.\n"
            "2 le coût au tarif 3615 de 1990.\n"
            "3 attente de la mire d'accueil.\n"
            "4 attente avant de quitter la\n"
            "  page de fin de connexion.\n"
            "5 auto : la vitesse la plus\n"
            "  haute du modèle (4800).\n"
            "6 réglages par un navigateur web.\n"
            "7 français, anglais, néerlandais.\n"
            "9 efface l'annuaire, le WiFi\n"
            "  ou les clés SSH.",
            "Type the number of a setting\n"
            "then ENVOI: its value moves to\n"
            "the next one and is remembered.\n"
            "\n"
            "1 two beeps when a call starts.\n"
            "2 the cost at the 1990 3615 rate.\n"
            "3 welcome screen waiting time.\n"
            "4 wait before leaving the\n"
            "  end of call page.\n"
            "5 auto: the highest speed of\n"
            "  the model (4800).\n"
            "6 settings from a web browser.\n"
            "7 French, English, Dutch.\n"
            "9 erases the directory, WiFi\n"
            "  or SSH keys.",
            "Typ een nummer en ENVOI: de\n"
            "waarde gaat naar de volgende\n"
            "en wordt onthouden.\n"
            "\n"
            "1 twee piepjes bij een oproep.\n"
            "2 de kosten, 3615-tarief 1990.\n"
            "3 wachttijd van het startscherm.\n"
            "4 wachttijd voor het verlaten\n"
            "  van de eindpagina.\n"
            "5 auto: de hoogste snelheid\n"
            "  van het model (4800).\n"
            "6 instellen via een webbrowser.\n"
            "7 Frans, Engels, Nederlands.\n"
            "9 wist gids, WiFi of SSH-sleutels.");
}

// ------------------------------------------------------------------ P54

namespace {

const char* effacement(int i) {
  switch (i) {
    case 0: return tr("Effacer l'annuaire ?", "Erase the directory?", "De gids wissen?");
    case 1: return tr("Effacer les réseaux WiFi ?", "Erase the WiFi networks?", "De WiFi-netwerken wissen?");
    case 2: return tr("Effacer les clés SSH ?", "Erase the SSH keys?", "De SSH-sleutels wissen?");
    default: return tr("Effacer tout ?", "Erase everything?", "Alles wissen?");
  }
}

}  // namespace

void PageReinitialisation::entrer(pages::Moteur&) {
  _champ.configurer(kColChamp, charte::kRangeeInvite, 1, true);
  _choix = -1;
}

void PageReinitialisation::dessiner(pages::Moteur& mo) {
  Minitel& m = mo.ecran();
  charte::bandeau(m, tr("REINITIALISATION", "RESET", "FABRIEKSINSTELLING"));
  charte::texte(m, 2, 6, tr("Effacer :", "Erase:", "Wissen:"));
  charte::choix(m, 8, '1', tr("L'annuaire (services d'origine)", "The directory (original services)",
                              "De gids (oorspronkelijke diensten)"));
  charte::choix(m, 10, '2', tr("Les réseaux WiFi mémorisés", "The saved WiFi networks", "De bewaarde WiFi-netwerken"));
  charte::choix(m, 12, '3', tr("Les clés SSH acceptées", "The accepted SSH keys", "De geaccepteerde SSH-sleutels"));
  charte::choix(m, 14, '4', tr("Tout (clés et pages comprises),", "Everything (keys and pages too),",
                              "Alles (ook sleutels en pagina's),"));
  charte::texte(m, 8, 15, tr("puis redémarrage", "then restart", "dan herstart"));
  dessinerConfirmation(mo);
  invite(m, _champ);
}

void PageReinitialisation::dessinerConfirmation(pages::Moteur& mo) {
  Minitel& m = mo.ecran();
  charte::effacer(m, 1, 17);
  charte::effacer(m, 1, 18);
  if (_choix < 0) return;
  charte::texte(m, 3, 17, effacement(_choix), CARACTERE_ROUGE);
  m.newXY(3, 18);
  m.attributs(charte::kValeur);
  m.print(tr("Oui ", "Yes ", "Ja "));
  charte::touche(m, "ENVOI");
  m.attributs(charte::kValeur);
  m.print(tr("  Non ", "  No ", "  Nee "));
  charte::touche(m, "ANNULATION");
}

void PageReinitialisation::replacerCurseur(pages::Moteur& mo) { _champ.placerCurseur(mo.ecran()); }

bool PageReinitialisation::touche(pages::Moteur& mo, const mio::Evenement& evt) {
  if (_choix >= 0) {
    // Confirmation en attente : ENVOI efface, ANNULATION renonce, le reste bipe.
    if (evt.est(mio::Touche::Envoi)) {
      effacer(mo);
    } else if (evt.est(mio::Touche::Annulation)) {
      _choix = -1;
      dessinerConfirmation(mo);
      replacerCurseur(mo);
    } else if (evt.est(mio::Touche::Retour) || evt.est(mio::Touche::Sommaire) || evt.est(mio::Touche::Guide)) {
      return false;
    } else {
      mo.ecran().bip();
    }
    return true;
  }
  if (!evt.est(mio::Touche::Envoi)) return _champ.touche(mo.ecran(), evt) != pages::Champ::Resultat::Ignore;
  const int c = _champ.texte()[0] - '1';
  _champ.vider(&mo.ecran());
  if (c < 0 || c > 3) {
    mo.ecran().bip();
    return true;
  }
  _choix = c;
  dessinerConfirmation(mo);
  replacerCurseur(mo);
  return true;
}

void PageReinitialisation::effacer(pages::Moteur& mo) {
  const int c = _choix;
  _choix = -1;
  switch (c) {
    case 0:
      annuaire::reinitialiser();
      mo.message(tr("Annuaire remis à l'origine", "Directory back to the original", "Gids teruggezet"), false);
      break;
    case 1:
      while (reseau::nbMemorises() > 0) reseau::oublier(0);
      mo.message(tr("Réseaux WiFi oubliés", "WiFi networks forgotten", "WiFi-netwerken vergeten"), false);
      break;
    case 2:
      hotes::toutOublier();
      mo.message(tr("Clés SSH oubliées", "SSH keys forgotten", "SSH-sleutels vergeten"), false);
      break;
    case 3:
      cles::toutOublier();
      vdt::toutOublier();
      reglages::effacerTout();
      DEBUG_UART.println("[Reglages] tout effacé, redémarrage");
      mo.ecran().newScreen();
      charte::grand(mo.ecran(), 8, 12, tr("REDEMARRAGE ...", "RESTARTING ...", "HERSTARTEN ..."));
      delay(500);
      ESP.restart();
      return;
  }
  dessinerConfirmation(mo);
  replacerCurseur(mo);
}

const char* PageReinitialisation::aide() const {
  return tr("Efface des données mémorisées.\n"
            "Tapez le numéro puis ENVOI ;\n"
            "une confirmation est demandée.\n"
            "\n"
            "1 remet les services d'origine\n"
            "  (vos fiches sont perdues).\n"
            "2 oublie les réseaux WiFi ; la\n"
            "  connexion en cours reste.\n"
            "3 oublie les empreintes SSH :\n"
            "  P72 les redemandera.\n"
            "4 efface tout, réglages, clés\n"
            "  privées et pages .vdt compris,\n"
            "  et redémarre.",
            "Erases saved data.\n"
            "Type the number then ENVOI;\n"
            "you will be asked to confirm.\n"
            "\n"
            "1 restores the original services\n"
            "  (your entries are lost).\n"
            "2 forgets the WiFi networks; the\n"
            "  current connection stays.\n"
            "3 forgets the SSH fingerprints:\n"
            "  P72 will ask for them again.\n"
            "4 erases everything, settings,\n"
            "  private keys and .vdt pages\n"
            "  included, and restarts.",
            "Wist bewaarde gegevens.\n"
            "Typ het nummer en ENVOI;\n"
            "er wordt om bevestiging gevraagd.\n"
            "\n"
            "1 zet de oorspronkelijke diensten\n"
            "  terug (uw fiches gaan verloren).\n"
            "2 vergeet de WiFi-netwerken; de\n"
            "  huidige verbinding blijft.\n"
            "3 vergeet de SSH-vingerafdrukken:\n"
            "  P72 vraagt ze opnieuw.\n"
            "4 wist alles, ook instellingen,\n"
            "  privésleutels en .vdt-pagina's,\n"
            "  en herstart.");
}
