#include "../config.h"

#include "../Pages/Charte.h"
#include "Pages.h"
#include "Portail.h"
#include "Reseau.h"

namespace {

constexpr int kRangeeActivite = 15;  // titre, puis kLignesJournal lignes
constexpr int kRangeeBarre = 17;
constexpr int kRangeeEtatMaj = 19;
constexpr int kColBarre = 2;
constexpr int kCasesBarre = 30;
constexpr uint32_t kEssaiMs = 2000;  // WiFi absent : nouvel essai d'ouverture

pages::Moteur* moteurP52 = nullptr;
portail::Maj majAffichee = portail::Maj::Aucune;

void progression() {
  if (moteurP52) pagePortail.dessinerActivite(*moteurP52);
}

}  // namespace

void PagePortail::entrer(pages::Moteur& mo) {
  moteurP52 = &mo;
  portail::surProgression(progression);
  portail::ouvrir(mo.io());
  _prochainEssai = millis() + kEssaiMs;
}

void PagePortail::dessiner(pages::Moteur& mo) {
  Minitel& m = mo.ecran();
  charte::bandeau(m, tr("PORTAIL WEB", "WEB PORTAL", "WEBPORTAAL"));
  _version = portail::version();
  _barre = -1;
  majAffichee = portail::Maj::Aucune;

  if (!portail::ouvert()) {
    charte::texte(m, 2, 8, tr("Le WiFi n'est pas connecté.", "WiFi is not connected.", "WiFi is niet verbonden."));
    charte::texte(m, 2, 10, tr("Le portail s'ouvrira dès que la", "The portal will open as soon as the",
                               "Het portaal opent zodra de"));
    charte::texte(m, 2, 11, tr("liaison sera établie (Sommaire, 3).", "link is up (main menu, 3).",
                               "verbinding er is (hoofdmenu, 3)."));
  } else {
    charte::texte(m, 2, 6, tr("Depuis un navigateur sur le même", "From a browser on the same",
                              "Open in een browser op hetzelfde"));
    charte::texte(m, 2, 7, tr("réseau WiFi, ouvrez :", "WiFi network, open:", "WiFi-netwerk:"));
    charte::grand(m, 2, 9, portail::adresse().c_str());
    m.newXY(2, 10);
    m.attributs(charte::kLibelle);
    m.print(tr("ou ", "or ", "of "));
    m.attributs(charte::kValeur);
    m.print("http://");
    m.print(portail::kNomHote);
    m.print(".local");
    charte::ligneInfo(m, 12, tr("Identifiant", "User name", "Gebruiker"), portail::kIdentifiant);
    charte::ligneInfo(m, 13, "Code", portail::code());
    dessinerActivite(mo);
  }

  charte::filet(m, 21);
  charte::texte(m, 2, charte::kRangeeInvite, tr("Fermé dès que vous quittez la page", "Closed as soon as you leave this page",
                                                "Gesloten zodra u de pagina verlaat"), charte::kLibelle);
  charte::rappel(m);
}

void PagePortail::dessinerActivite(pages::Moteur& mo) {
  Minitel& m = mo.ecran();
  const portail::Maj etat = portail::maj();

  if (etat == portail::Maj::Aucune) {
    charte::texte(m, 2, kRangeeActivite, tr("Activité", "Activity", "Activiteit"), charte::kLibelle);
    for (int i = 0; i < portail::kLignesJournal; ++i) {
      charte::texte(m, 2, kRangeeActivite + 1 + i, portail::journal(i));
      m.cancel();
    }
    return;
  }

  // Mise à jour : la zone d'activité devient une barre de progression.
  if (_barre < 0) {
    for (int r = kRangeeActivite; r <= kRangeeEtatMaj; ++r) charte::effacer(m, 1, r);
    char t[40];
    snprintf(t, sizeof(t), tr("Mise à jour depuis %s", "Update from %s", "Update vanaf %s"), portail::majSource());
    charte::texte(m, 2, kRangeeActivite, t, charte::kTitre);
    // Le fond de la barre en bleu (gris foncé sur un écran monochrome).
    m.newXY(kColBarre, kRangeeBarre);
    m.graphicMode();
    m.attributs(CARACTERE_BLEU);
    m.graphic(0b111111);
    m.repeat(kCasesBarre - 1);
    m.textMode();
    _barre = 0;
  }
  const int cases = portail::majPourcent() * kCasesBarre / 100;
  if (cases > _barre) {
    m.newXY(kColBarre + _barre, kRangeeBarre);
    m.graphicMode();
    m.attributs(CARACTERE_JAUNE);
    m.graphic(0b111111);
    if (cases - _barre > 1) m.repeat(cases - _barre - 1);
    m.textMode();
    _barre = cases;
  }
  char p[8];
  snprintf(p, sizeof(p), "%3d %%", portail::majPourcent());
  charte::texte(m, kColBarre + kCasesBarre + 2, kRangeeBarre, p);

  if (etat != majAffichee) {
    majAffichee = etat;
    charte::effacer(m, 1, kRangeeEtatMaj);
    switch (etat) {
      case portail::Maj::EnCours:
        charte::texte(m, 2, kRangeeEtatMaj, tr("Ne coupez pas l'alimentation", "Do not switch off the power",
                                               "Schakel de stroom niet uit"), CARACTERE_ROUGE);
        break;
      case portail::Maj::Reussie:
        charte::texte(m, 2, kRangeeEtatMaj, tr("Réussie : redémarrage...", "Done: restarting...", "Gelukt: herstarten..."),
                      CARACTERE_VERT);
        break;
      case portail::Maj::Echouee: {
        char t[48];
        snprintf(t, sizeof(t), tr("Refusée : %.26s", "Refused: %.26s", "Geweigerd: %.26s"), portail::majErreur());
        charte::texte(m, 2, kRangeeEtatMaj, t, CARACTERE_ROUGE);
        break;
      }
      case portail::Maj::Aucune: break;
    }
  }
}

void PagePortail::tic(pages::Moteur& mo) {
  if (!portail::ouvert()) {
    if (static_cast<int32_t>(millis() - _prochainEssai) < 0) return;
    _prochainEssai = millis() + kEssaiMs;
    if (portail::ouvrir(mo.io())) mo.reafficher();
    return;
  }
  if (portail::langueAChange()) {
    mo.reafficher();
    return;
  }
  if (portail::version() != _version) {
    _version = portail::version();
    dessinerActivite(mo);
  }
}

const char* PagePortail::aide() const {
  return tr("Le portail règle EspTel depuis un\n"
            "ordinateur ou un téléphone :\n"
            "annuaire (fiches, import, export\n"
            "JSON), réglages, réseaux WiFi et\n"
            "mise à jour du firmware.\n"
            "\n"
            "Le navigateur demande\n"
            "l'identifiant et le code affichés.\n"
            "Le code change à chaque ouverture.\n"
            "\n"
            "L'IDE Arduino voit aussi l'ESP32\n"
            "comme port réseau esptel ; le mot\n"
            "de passe est le même code.",
            "The portal sets up EspTel from a\n"
            "computer or a phone: directory\n"
            "(entries, JSON import, export),\n"
            "settings, WiFi networks and\n"
            "firmware update.\n"
            "\n"
            "The browser asks for the user\n"
            "name and code shown here.\n"
            "The code changes at each opening.\n"
            "\n"
            "The Arduino IDE also sees the\n"
            "ESP32 as network port esptel;\n"
            "the password is the same code.",
            "Het portaal stelt EspTel in vanaf\n"
            "een computer of telefoon: gids\n"
            "(fiches, JSON-import, export),\n"
            "instellingen, WiFi-netwerken en\n"
            "firmware-update.\n"
            "\n"
            "De browser vraagt de getoonde\n"
            "gebruikersnaam en code.\n"
            "De code wijzigt bij elke opening.\n"
            "\n"
            "De Arduino IDE ziet de ESP32 ook\n"
            "als netwerkpoort esptel; het\n"
            "wachtwoord is dezelfde code.");
}
