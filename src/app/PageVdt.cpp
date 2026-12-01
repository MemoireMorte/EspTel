#include "../config.h"

#include "../Pages/Charte.h"
#include "Pages.h"
#include "Vdt.h"

void PageVdt::dessiner(pages::Moteur& mo) {
  if (vdt::afficher(mo.io(), _nom)) return;
  // Supprimée depuis le portail entre-temps.
  Minitel& m = mo.ecran();
  charte::bandeau(m, tr("PAGE LOCALE", "LOCAL PAGE", "LOKALE PAGINA"));
  char t[40];
  snprintf(t, sizeof(t), tr("La page %s n'existe plus.", "Page %s no longer exists.", "Pagina %s bestaat niet meer."), _nom);
  charte::texte(m, 2, 8, t);
  charte::rappel(m);
}

const char* PageVdt::aide() const {
  return tr("Page locale : un fichier .vdt\n"
            "déposé par le portail web\n"
            "(Paramètres, choix 6), affiché\n"
            "quand son nom est tapé au\n"
            "Sommaire.\n"
            "\n"
            "RETOUR ou SOMMAIRE la quittent.",
            "Local page: a .vdt file sent\n"
            "through the web portal\n"
            "(Settings, choice 6), shown\n"
            "when its name is typed in the\n"
            "main menu.\n"
            "\n"
            "RETOUR or SOMMAIRE leave it.",
            "Lokale pagina: een .vdt-bestand\n"
            "via het webportaal geplaatst\n"
            "(Instellingen, keuze 6), getoond\n"
            "als de naam in het hoofdmenu\n"
            "wordt getypt.\n"
            "\n"
            "RETOUR of SOMMAIRE verlaten hem.");
}
