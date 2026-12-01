#include "../config.h"

#include "../Pages/Charte.h"
#include "Appel.h"
#include "Pages.h"

namespace {

constexpr int kColMdp = 4;
constexpr int kRangeeMdp = 11;  // et 12 : 44 caractères sur deux rangées de 22
constexpr uint8_t kLargeurMdp = 22;

// « nas.local:22 », coupé à `colonnes` caractères.
void hotePort(char* dest, size_t taille, int colonnes) {
  const annuaire::Fiche& f = appel::fiche();
  char t[72];
  snprintf(t, sizeof(t), "%s:%u", f.hote, f.port ? f.port : 22);
  strlcpy(dest, t, min(taille, size_t(colonnes) + 1));
}

// « ssh-ed25519 » → « ED25519 », « ecdsa-sha2-nistp256 » → « ECDSA ».
void nomCle(const char* type, char* dest, size_t taille) {
  if (strncmp(type, "ssh-", 4) == 0) type += 4;
  size_t k = 0;
  for (; type[k] && type[k] != '-' && k + 1 < taille; ++k) dest[k] = char(toupper(static_cast<unsigned char>(type[k])));
  dest[k] = '\0';
}

void abandon(Minitel& m) {
  m.newXY(14, charte::kRangeeRappel);
  charte::touche(m, "CONNEXION/FIN");
  m.attributs(charte::kLibelle);
  m.print(tr(" : abandon", ": cancel", ": afbreken"));
}

}  // namespace

// ------------------------------------------------------------------ P71

void PageIdentification::entrer(pages::Moteur&) {
  _champ.configurer(kColMdp, kRangeeMdp, 44, false, kLargeurMdp);
  _champ.masquer(true);
}

void PageIdentification::dessiner(pages::Moteur& mo) {
  Minitel& m = mo.ecran();
  charte::bandeau(m, "IDENTIFICATION", nullptr);
  char t[40];
  nomAffiche(appel::fiche().nom, t, sizeof(t), 26);
  charte::ligneInfo(m, 6, tr("Service", "Service", "Dienst"), t);
  hotePort(t, sizeof(t), 26);
  charte::ligneInfo(m, 7, tr("Hôte", "Host", "Host"), t);
  nomAffiche(appel::fiche().utilisateur, t, sizeof(t), 26);
  charte::ligneInfo(m, 8, tr("Utilisateur", "User", "Gebruiker"), t);

  charte::texte(m, 2, kRangeeMdp - 1, tr("Mot de passe :", "Password:", "Wachtwoord:"));
  _champ.dessiner(m);
  if (appel::essai() > 1) {
    snprintf(t, sizeof(t), tr("Refusé : essai %d sur 3.", "Refused: try %d of 3.", "Geweigerd: poging %d van 3."),
             appel::essai());
    charte::texte(m, 2, 14, t, CARACTERE_ROUGE);
  }
  charte::texte(m, 2, 16, tr("Majuscule : Maj + lettre.", "Capital: Maj + letter.", "Hoofdletter: Maj + letter."),
                charte::kLibelle);
  charte::texte(m, 2, 17, tr("Chaque lettre reste visible", "Each letter stays visible", "Elke letter blijft even"),
                charte::kLibelle);
  charte::texte(m, 2, 18, tr("un instant. Rien n'est mémorisé.", "a moment. Nothing is saved.",
                             "zichtbaar. Niets wordt bewaard."), charte::kLibelle);

  charte::filet(m, 21);
  m.newXY(2, charte::kRangeeInvite);
  m.attributs(charte::kValeur);
  m.print(tr("Se connecter     → ", "Log in           → ", "Aanmelden        → "));
  charte::touche(m, "ENVOI");
  m.newXY(2, 23);
  m.attributs(charte::kValeur);
  m.print(tr("Renoncer         → ", "Give up          → ", "Afzien           → "));
  charte::touche(m, "ANNULATION");
  abandon(m);
}

void PageIdentification::replacerCurseur(pages::Moteur& mo) { _champ.placerCurseur(mo.ecran()); }

bool PageIdentification::touche(pages::Moteur& mo, const mio::Evenement& evt) {
  if (evt.est(mio::Touche::Envoi)) {
    if (_champ.vide()) {
      mo.message(tr("Tapez le mot de passe", "Type the password", "Typ het wachtwoord"));
      return true;
    }
    appel::repondreMotDePasse(_champ.texte());
    _champ.vider();
    mo.retour();
    return true;
  }
  if (evt.est(mio::Touche::ConnexionFin)) {
    appel::abandonner();
    mo.retour();
    return true;
  }
  if (evt.est(mio::Touche::Guide)) return false;
  const pages::Champ::Resultat r = _champ.touche(mo.ecran(), evt);
  if (_champ.dernierEnClair()) _clairDepuis = millis();
  if (r == pages::Champ::Resultat::Abandon) {
    appel::repondreMotDePasse(nullptr);
    mo.retour();
  } else if (r == pages::Champ::Resultat::Ignore) {
    mo.ecran().bip();
  }
  return true;
}

void PageIdentification::tic(pages::Moteur& mo) {
  // L'appel a pu finir sans nous (délai dépassé, serveur parti) : P70 conclut.
  if (!appel::attendReponse()) {
    mo.retour();
    return;
  }
  if (_champ.dernierEnClair() && millis() - _clairDepuis > kClairMs) _champ.cacherDernier(mo.ecran());
}

const char* PageIdentification::aide() const {
  return tr("Le serveur SSH demande le mot\n"
            "de passe de cet utilisateur.\n"
            "Il s'affiche en étoiles ; la\n"
            "dernière lettre tapée reste\n"
            "visible un instant pour en\n"
            "vérifier la casse.\n"
            "\n"
            "ENVOI se connecte. Après trois\n"
            "refus, l'appel échoue.\n"
            "ANNULATION sur le champ vide\n"
            "renonce à l'appel.\n"
            "\n"
            "Pour ne plus le taper, mettez-le\n"
            "dans la fiche du service (P22).",
            "The SSH server asks for the\n"
            "password of this user.\n"
            "It shows as stars; the last\n"
            "letter typed stays visible a\n"
            "moment to check its case.\n"
            "\n"
            "ENVOI logs in. After three\n"
            "refusals, the call fails.\n"
            "ANNULATION on the empty field\n"
            "gives up the call.\n"
            "\n"
            "To stop typing it, put it in\n"
            "the service entry (P22).",
            "De SSH-server vraagt het\n"
            "wachtwoord van deze gebruiker.\n"
            "Het verschijnt als sterretjes;\n"
            "de laatst getypte letter blijft\n"
            "even zichtbaar om de hoofdletter\n"
            "te controleren.\n"
            "\n"
            "ENVOI meldt aan. Na drie\n"
            "weigeringen mislukt de oproep.\n"
            "ANNULATION op het lege veld\n"
            "ziet af van de oproep.\n"
            "\n"
            "Zet het in de fiche van de\n"
            "dienst (P22) om het niet meer\n"
            "te typen.");
}

// ------------------------------------------------------------------ P72

void PageCle::dessiner(pages::Moteur& mo) {
  Minitel& m = mo.ecran();
  charte::bandeau(m, tr("SECURITE", "SECURITY", "BEVEILIGING"), nullptr);
  char t[52];
  charte::texte(m, 2, 6, tr("Première connexion à :", "First connection to:", "Eerste verbinding met:"));
  hotePort(t, sizeof(t), 36);
  charte::texte(m, 4, 7, t);

  char type[16];
  nomCle(appel::typeCle(), type, sizeof(type));
  snprintf(t, sizeof(t), tr("Empreinte de la clé (%s) :", "Key fingerprint (%s):", "Vingerafdruk sleutel (%s):"), type);
  charte::texte(m, 2, 9, t);
  // SHA256: et 43 caractères : 34 sur la première rangée, la suite dessous.
  const char* e = appel::empreinte();
  strlcpy(t, e, min(sizeof(t), size_t(35)));
  charte::texte(m, 4, 10, t, CARACTERE_VERT);
  if (strlen(e) > 34) charte::texte(m, 4, 11, e + 34, CARACTERE_VERT);

  charte::texte(m, 2, 13, tr("Vérifiez-la sur le serveur :", "Check it on the server:", "Controleer hem op de server:"));
  charte::texte(m, 2, 14, tr("ssh-keygen -lf <clé publique>", "ssh-keygen -lf <public key>", "ssh-keygen -lf <publieke sleutel>"),
                charte::kLibelle);
  charte::texte(m, 2, 16, tr("Une empreinte différente lors d'une", "A different fingerprint on a later",
                             "Een andere vingerafdruk bij een"));
  charte::texte(m, 2, 17, tr("prochaine connexion bloquera l'appel.", "connection will block the call.",
                             "volgende verbinding blokkeert."));

  charte::filet(m, 21);
  m.newXY(2, charte::kRangeeInvite);
  m.attributs(charte::kValeur);
  m.print(tr("Accepter et mémoriser → ", "Accept and remember   → ", "Accepteren en bewaren → "));
  charte::touche(m, "ENVOI");
  m.newXY(2, 23);
  m.attributs(charte::kValeur);
  m.print(tr("Refuser               → ", "Refuse                → ", "Weigeren              → "));
  charte::touche(m, "ANNULATION");
  abandon(m);
}

bool PageCle::touche(pages::Moteur& mo, const mio::Evenement& evt) {
  if (evt.est(mio::Touche::Envoi) || evt.est(mio::Touche::Annulation)) {
    appel::repondreCle(evt.est(mio::Touche::Envoi));
    mo.retour();
    return true;
  }
  if (evt.est(mio::Touche::ConnexionFin)) {
    appel::abandonner();
    mo.retour();
    return true;
  }
  if (evt.est(mio::Touche::Guide)) return false;
  mo.ecran().bip();
  return true;
}

void PageCle::tic(pages::Moteur& mo) {
  if (!appel::attendReponse()) mo.retour();
}

const char* PageCle::aide() const {
  return tr("Ce serveur SSH n'a jamais été\n"
            "appelé : sa clé est inconnue.\n"
            "\n"
            "Comparez l'empreinte avec celle\n"
            "du serveur (ssh-keygen -lf sur\n"
            "sa clé publique, dans /etc/ssh).\n"
            "\n"
            "ENVOI l'accepte et la mémorise ;\n"
            "aux appels suivants, une clé\n"
            "différente bloquera l'appel.\n"
            "ANNULATION refuse et raccroche.",
            "This SSH server was never\n"
            "called: its key is unknown.\n"
            "\n"
            "Compare the fingerprint with the\n"
            "server's (ssh-keygen -lf on its\n"
            "public key, in /etc/ssh).\n"
            "\n"
            "ENVOI accepts and remembers it;\n"
            "on later calls, a different key\n"
            "will block the call.\n"
            "ANNULATION refuses and hangs up.",
            "Deze SSH-server is nooit gebeld:\n"
            "zijn sleutel is onbekend.\n"
            "\n"
            "Vergelijk de vingerafdruk met die\n"
            "van de server (ssh-keygen -lf op\n"
            "zijn publieke sleutel, /etc/ssh).\n"
            "\n"
            "ENVOI accepteert en bewaart hem;\n"
            "bij latere oproepen blokkeert een\n"
            "andere sleutel de oproep.\n"
            "ANNULATION weigert en hangt op.");
}
