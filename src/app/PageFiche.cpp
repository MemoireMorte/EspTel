#include "../config.h"

#include <time.h>

#include "../Pages/Charte.h"
#include "Pages.h"

namespace {

constexpr int kColChamp = 10;
constexpr int kLargeurValeur = 26;  // colonnes 14 à 39

// Les lettres de commande suivent la langue : M/S, E(dit)/D(elete), W(ijzigen)/V(erwijderen).
char lettreModifier() { return trLettre('M', 'E', 'W'); }
char lettreSupprimer() { return trLettre('S', 'D', 'V'); }

void duree(uint32_t s, char* t, size_t n) {
  snprintf(t, n, "%02lu:%02lu:%02lu", (unsigned long)(s / 3600), (unsigned long)(s / 60 % 60),
           (unsigned long)(s % 60));
}

}  // namespace

void PageFiche::entrer(pages::Moteur&) { _champ.configurer(kColChamp, charte::kRangeeInvite, 1, true); }

void PageFiche::dessiner(pages::Moteur& mo) {
  Minitel& m = mo.ecran();
  const annuaire::Fiche& f = annuaire::fiche(_indice);
  char t[48];
  nomAffiche(f.nom, t, sizeof(t), 30);
  charte::bandeau(m, t, nullptr);

  charte::ligneInfo(m, 6, "Code", f.code);
  charte::ligneInfo(m, 7, tr("Protocole", "Protocol", "Protocol"), annuaire::nomProtocole(f.proto));
  // L'adresse peut tenir sur deux rangées.
  char morceau[kLargeurValeur + 1];
  strlcpy(morceau, f.hote, sizeof(morceau));
  charte::ligneInfo(m, 8, tr("Adresse", "Address", "Adres"), morceau);
  if (strlen(f.hote) > kLargeurValeur) charte::texte(m, 14, 9, f.hote + kLargeurValeur);
  ses::Cible c;  // pour le port par défaut du protocole
  c.protocole = f.proto;
  c.port = f.port;
  snprintf(t, sizeof(t), f.port ? "%u" : tr("%u (défaut)", "%u (default)", "%u (standaard)"), c.portEffectif());
  charte::ligneInfo(m, 10, "Port", t);
  int rangee = 11;
  if (f.proto == ses::Protocole::Ws || f.proto == ses::Protocole::Wss) {
    strlcpy(morceau, f.chemin, sizeof(morceau));
    charte::ligneInfo(m, rangee++, tr("Chemin", "Path", "Pad"), morceau);
  } else if (f.proto == ses::Protocole::Ssh) {
    charte::ligneInfo(m, rangee++, tr("Utilisateur", "User", "Gebruiker"), f.utilisateur[0] ? f.utilisateur : "-");
    if (f.cle[0]) charte::ligneInfo(m, rangee++, tr("Clé SSH", "SSH key", "SSH-sleutel"), f.cle);
  }
  charte::ligneInfo(m, rangee++, tr("Affichage", "Display", "Weergave"), annuaire::nomAffichage(f.affichage));
  t[0] = '\0';
  if (f.echo) strlcat(t, tr("écho ", "echo ", "echo "), sizeof(t));
  if (f.defilement) strlcat(t, tr("rouleau ", "scroll ", "rollen "), sizeof(t));
  if (f.finTransmise) strlcat(t, tr("FIN au serveur ", "FIN to server ", "FIN naar server "), sizeof(t));
  if (f.reconnexion) strlcat(t, tr("reconnexion", "reconnect", "herverbinden"), sizeof(t));
  charte::ligneInfo(m, rangee++, tr("Options", "Options", "Opties"), t[0] ? t : "-");
  if (f.derniere) {
    const time_t d = f.derniere;
    struct tm local;
    localtime_r(&d, &local);
    strftime(t, sizeof(t), tr("%d/%m/%Y %H:%M", "%Y-%m-%d %H:%M", "%d-%m-%Y %H:%M"), &local);
    charte::ligneInfo(m, rangee++, tr("Dernière", "Last call", "Laatste"), t);
  }
  if (f.cumulS) {
    duree(f.cumulS, t, sizeof(t));
    charte::ligneInfo(m, rangee++, tr("Cumul", "Total", "Totaal"), t);
  }

  // L'invite clignote, comme celle des anciens annuaires.
  m.newXY(9, 18);
  m.attributs(CLIGNOTEMENT);
  charte::touche(m, "CONNEXION/FIN");
  m.attributs(FIXE);
  m.attributs(charte::kValeur);
  m.print(tr(" : appel", ": call", ": oproep"));

  charte::filet(m, 21);
  charte::texte(m, 2, charte::kRangeeInvite, tr("Choix :", "Choice:", "Keuze:"));
  _champ.dessiner(m);
  m.newXY(kColChamp + 2, charte::kRangeeInvite);
  m.attributs(charte::kValeur);
  m.print(tr("puis ", "then ", "dan "));
  charte::touche(m, "ENVOI");
  m.newXY(2, 23);
  const char modifier[2] = {lettreModifier(), '\0'};
  const char supprimer[2] = {lettreSupprimer(), '\0'};
  charte::touche(m, modifier);
  m.attributs(charte::kLibelle);
  m.print(tr(" Modifier   ", " Edit       ", " Wijzigen   "));
  charte::touche(m, supprimer);
  m.attributs(charte::kLibelle);
  m.print(tr(" Supprimer", " Delete", " Verwijderen"));
  charte::rappel(m);
}

void PageFiche::replacerCurseur(pages::Moteur& mo) { _champ.placerCurseur(mo.ecran()); }

bool PageFiche::touche(pages::Moteur& mo, const mio::Evenement& evt) {
  if (evt.est(mio::Touche::ConnexionFin)) {
    appeler(mo, annuaire::fiche(_indice), _indice);
    return true;
  }
  if (evt.est(mio::Touche::Envoi)) {
    const char c = _champ.texte()[0];
    _champ.vider(&mo.ecran());
    if (c == lettreModifier()) {
      pageEdition.modifier(_indice);
      mo.aller(pageEdition);
    } else if (c == lettreSupprimer()) {
      mo.aller(pageSuppression);
    } else if (c) {
      mo.message(tr("Choix inconnu", "Unknown choice", "Onbekende keuze"));
    } else {
      mo.message(tr("Tapez M ou S", "Type E or D", "Typ W of V"));
    }
    return true;
  }
  return _champ.touche(mo.ecran(), evt) != pages::Champ::Resultat::Ignore;
}

const char* PageFiche::aide() const {
  return tr("La fiche d'un service.\n"
            "\n"
            "CONNEXION/FIN appelle le service.\n"
            "Pendant la session, CONNEXION/FIN\n"
            "raccroche (ou Ctrl+R si la fiche\n"
            "transmet FIN au serveur).\n"
            "\n"
            "M puis ENVOI : modifier la fiche.\n"
            "S puis ENVOI : la supprimer.",
            "The details of a service.\n"
            "\n"
            "CONNEXION/FIN calls the service.\n"
            "During the session, CONNEXION/FIN\n"
            "hangs up (or Ctrl+R if the entry\n"
            "sends FIN to the server).\n"
            "\n"
            "E then ENVOI: edit the entry.\n"
            "D then ENVOI: delete it.",
            "De fiche van een dienst.\n"
            "\n"
            "CONNEXION/FIN belt de dienst.\n"
            "Tijdens de sessie hangt\n"
            "CONNEXION/FIN op (of Ctrl+R als\n"
            "de fiche FIN naar de server\n"
            "stuurt).\n"
            "\n"
            "W dan ENVOI: fiche wijzigen.\n"
            "V dan ENVOI: fiche verwijderen.");
}

// ------------------------------------------------------------------ P23

void PageSuppression::dessiner(pages::Moteur& mo) {
  Minitel& m = mo.ecran();
  const annuaire::Fiche& f = annuaire::fiche(pageFiche.indice());
  charte::bandeau(m, tr("SUPPRESSION", "DELETE", "VERWIJDEREN"));
  charte::texte(m, 2, 7, tr("Supprimer ce service de l'annuaire ?", "Delete this service from the directory?",
                            "Deze dienst uit de gids verwijderen?"));
  char nom[32];
  nomAffiche(f.nom, nom, sizeof(nom), 30);
  charte::grand(m, 4, 10, nom);
  char t[24];
  snprintf(t, sizeof(t), "code %s", f.code);  // « code » dans les trois langues
  charte::texte(m, 4, 12, t, charte::kLibelle);
  charte::texte(m, 2, 15, tr("La fiche sera perdue.", "The entry will be lost.", "De fiche gaat verloren."),
                charte::kLibelle);

  charte::filet(m, 21);
  m.newXY(2, charte::kRangeeInvite);
  m.attributs(charte::kValeur);
  m.print(tr("Supprimer        → ", "Delete           → ", "Verwijderen      → "));
  charte::touche(m, "ENVOI");
  m.newXY(2, 23);
  m.attributs(charte::kValeur);
  m.print(tr("Garder la fiche  → ", "Keep the entry   → ", "Fiche bewaren    → "));
  charte::touche(m, "RETOUR");
}

bool PageSuppression::touche(pages::Moteur& mo, const mio::Evenement& evt) {
  if (!evt.est(mio::Touche::Envoi)) return false;
  char t[48];
  char nom[28];
  nomAffiche(annuaire::fiche(pageFiche.indice()).nom, nom, sizeof(nom), 24);
  snprintf(t, sizeof(t), tr("%s supprimé", "%s deleted", "%s verwijderd"), nom);
  annuaire::supprimer(pageFiche.indice());
  mo.retourA(pageAnnuaire);
  mo.message(t, false);
  return true;
}

const char* PageSuppression::aide() const {
  return tr("ENVOI supprime la fiche de\n"
            "l'annuaire, RETOUR la garde.",
            "ENVOI deletes the entry from\n"
            "the directory, RETOUR keeps it.",
            "ENVOI verwijdert de fiche uit\n"
            "de gids, RETOUR bewaart hem.");
}
