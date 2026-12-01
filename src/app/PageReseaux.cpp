#include "../config.h"

#include "../Pages/Charte.h"
#include "Pages.h"
#include "Reseau.h"

namespace {

constexpr int kParPage = 8;
constexpr int kRangeeListe = 7;  // rangées 7 à 14
constexpr int kColNom = 6;
constexpr int kColSignal = 26;
constexpr int kColSecu = 34;
constexpr int kColChamp = 7;

// Lettres de commande selon la langue : R(elancer)/R(escan)/Z(oeken), M(anuel)/H(idden)/V(erborgen).
char lettreRecherche() { return trLettre('R', 'R', 'Z'); }
char lettreCache() { return trLettre('M', 'H', 'V'); }

}  // namespace

int PageReseaux::nbPages() const {
  const int n = reseau::nbTrouves();
  return n ? (n + kParPage - 1) / kParPage : 1;
}

void PageReseaux::entrer(pages::Moteur&) {
  _champ.configurer(kColChamp, charte::kRangeeInvite, 2, true);
  _page = 0;
  reseau::lancerRecherche();
}

void PageReseaux::dessiner(pages::Moteur& mo) {
  Minitel& m = mo.ecran();
  charte::bandeau(m, tr("RESEAUX WIFI", "WIFI NETWORKS", "WIFI-NETWERKEN"), nullptr);

  m.newXY(2, 5);
  m.attributs(charte::kLibelle);
  m.print(tr("N°", "No", "Nr"));
  charte::texte(m, kColNom, 5, tr("RESEAU", "NETWORK", "NETWERK"), charte::kLibelle);
  charte::texte(m, kColSignal, 5, tr("SIGNAL", "SIGNAL", "SIGNAAL"), charte::kLibelle);
  charte::texte(m, kColSecu, 5, tr("SECU", "SECU", "BEV."), charte::kLibelle);
  dessinerListe(mo);

  charte::choix(m, 16, lettreRecherche(), tr("Relancer la recherche", "Search again", "Opnieuw zoeken"));
  charte::choix(m, 17, lettreCache(), tr("Saisir un nom de réseau caché", "Type the name of a hidden network",
                                         "Naam van verborgen netwerk typen"));

  charte::filet(m, 21);
  charte::texte(m, 2, charte::kRangeeInvite, tr("N° :", "No:", "Nr:"));
  _champ.dessiner(m);
  m.newXY(kColChamp + 3, charte::kRangeeInvite);
  m.attributs(charte::kValeur);
  m.print(tr("puis ", "then ", "dan "));
  charte::touche(m, "ENVOI");
  charte::rappel(m, true);
}

void PageReseaux::dessinerListe(pages::Moteur& mo) {
  Minitel& m = mo.ecran();
  _rechercheAffichee = reseau::rechercheEnCours();
  const int n = reseau::nbTrouves();
  if (_page >= nbPages()) _page = 0;

  // Numéro de page à droite du bandeau (rangée 3).
  char num[16];
  snprintf(num, sizeof(num), "%d/%d", _page + 1, nbPages());
  charte::effacer(m, 35, 3);
  charte::texte(m, 41 - static_cast<int>(strlen(num)), 3, num, charte::kLibelle);

  const bool connecte = reseau::etat() == reseau::Etat::Connecte;
  for (int k = 0; k < kParPage; ++k) {
    const int rangee = kRangeeListe + k;
    const int i = _page * kParPage + k;
    if (_rechercheAffichee || i >= n) {
      charte::effacer(m, 1, rangee);
      continue;
    }
    const reseau::Trouve& t = reseau::trouve(i);
    m.newXY(2, rangee);
    m.attributs(INVERSION_FOND);
    char t3[16];
    snprintf(t3, sizeof(t3), "%2d ", i + 1);
    m.print(t3);
    m.attributs(FOND_NORMAL);
    char nom[24];
    nomAffiche(t.ssid, nom, sizeof(nom), kColSignal - kColNom - 1);
    // Le réseau connecté en vert, les réseaux mémorisés marqués d'une étoile.
    const bool actuel = connecte && strcmp(t.ssid, reseau::ssid()) == 0;
    m.newXY(kColNom, rangee);
    m.attributs(actuel ? CARACTERE_VERT : charte::kValeur);
    m.print(nom);
    if (reseau::indiceMemorise(t.ssid) >= 0) {
      m.attributs(charte::kLibelle);
      m.print("*");
    }
    m.cancel();
    m.newXY(kColSignal, rangee);
    charte::barres(m, reseau::barres(t.rssi));
    charte::texte(m, kColSecu, rangee, reseau::nomSecu(t.secu));
  }
  if (_rechercheAffichee) {
    charte::texte(m, 6, kRangeeListe + 2, tr("Recherche des réseaux...", "Searching for networks...", "Netwerken zoeken..."),
                  charte::kLibelle);
  } else if (n == 0) {
    charte::texte(m, 6, kRangeeListe + 2, tr("Aucun réseau trouvé.", "No network found.", "Geen netwerk gevonden."),
                  charte::kLibelle);
  }
}

void PageReseaux::tic(pages::Moteur& mo) {
  if (_rechercheAffichee && !reseau::rechercheEnCours()) {
    dessinerListe(mo);
    replacerCurseur(mo);
  }
}

void PageReseaux::replacerCurseur(pages::Moteur& mo) { _champ.placerCurseur(mo.ecran()); }

bool PageReseaux::touche(pages::Moteur& mo, const mio::Evenement& evt) {
  if (evt.est(mio::Touche::Envoi)) {
    valider(mo);
    return true;
  }
  if (evt.est(mio::Touche::Suite) || (evt.est(mio::Touche::Retour) && _page > 0)) {
    const int p = _page + (evt.est(mio::Touche::Suite) ? 1 : -1);
    if (_rechercheAffichee || p >= nbPages()) {
      mo.ecran().bip();
      return true;
    }
    _page = p;
    dessinerListe(mo);
    replacerCurseur(mo);
    return true;
  }
  return _champ.touche(mo.ecran(), evt) != pages::Champ::Resultat::Ignore;
}

void PageReseaux::valider(pages::Moteur& mo) {
  char saisie[4];
  strlcpy(saisie, _champ.texte(), sizeof(saisie));
  _champ.vider(&mo.ecran());

  const char recherche[2] = {lettreRecherche(), '\0'};
  const char cache[2] = {lettreCache(), '\0'};
  if (strcmp(saisie, recherche) == 0) {
    reseau::lancerRecherche();
    _page = 0;
    dessinerListe(mo);
    replacerCurseur(mo);
    return;
  }
  if (strcmp(saisie, cache) == 0) {
    pageMotDePasse.preparerCache();
    mo.aller(pageMotDePasse);
    return;
  }

  const int n = atoi(saisie);
  if (_rechercheAffichee || n < 1 || n > reseau::nbTrouves()) {
    mo.message(saisie[0] ? tr("Numéro inconnu", "Unknown number", "Onbekend nummer")
                         : tr("Tapez un numéro", "Type a number", "Typ een nummer"));
    return;
  }
  const reseau::Trouve& t = reseau::trouve(n - 1);
  if (reseau::secuEntreprise(t.secu)) {
    mo.message(tr("Réseau d'entreprise : non géré", "Enterprise network: not supported",
                  "Bedrijfsnetwerk: niet ondersteund"));
    return;
  }
  if (reseau::secuOuverte(t.secu)) {
    reseau::connecter(t.ssid, "");
    mo.retourA(pageWifi);
    return;
  }
  const int k = reseau::indiceMemorise(t.ssid);
  pageMotDePasse.preparer(t.ssid, t.secu, k >= 0 ? reseau::motDePasse(k) : "");
  mo.aller(pageMotDePasse);
}

const char* PageReseaux::aide() const {
  return tr("Les réseaux WiFi autour, du plus\n"
            "fort au plus faible.\n"
            "\n"
            "Tapez le numéro d'un réseau puis\n"
            "ENVOI : un réseau ouvert (---) se\n"
            "connecte tout de suite, sinon le\n"
            "mot de passe est demandé.\n"
            "\n"
            "* : réseau mémorisé, son mot de\n"
            "passe est déjà rempli.\n"
            "\n"
            "R relance la recherche, M permet\n"
            "de saisir un réseau caché.\n"
            "SUITE et RETOUR changent de page.",
            "The WiFi networks around, from\n"
            "the strongest to the weakest.\n"
            "\n"
            "Type the number of a network then\n"
            "ENVOI: an open network (---)\n"
            "connects at once, otherwise the\n"
            "password is asked.\n"
            "\n"
            "*: saved network, its password\n"
            "is already filled in.\n"
            "\n"
            "R searches again, H lets you\n"
            "type a hidden network.\n"
            "SUITE and RETOUR change page.",
            "De WiFi-netwerken in de buurt,\n"
            "van sterk naar zwak.\n"
            "\n"
            "Typ het nummer van een netwerk\n"
            "en ENVOI: een open netwerk (---)\n"
            "verbindt meteen, anders wordt\n"
            "het wachtwoord gevraagd.\n"
            "\n"
            "*: bewaard netwerk, het\n"
            "wachtwoord is al ingevuld.\n"
            "\n"
            "Z zoekt opnieuw, V laat een\n"
            "verborgen netwerk typen.\n"
            "SUITE en RETOUR: andere pagina.");
}
