//  /$$$$$$$   /$$$$$$   /$$$$$$         /$$$$$$   /$$$$$$   /$$$$$$  /$$$$$$$
// | $$__  $$ /$$__  $$ /$$__  $$       /$$__  $$ /$$$_  $$ /$$__  $$| $$____/
// | $$  \ $$| $$  \__/| $$  \ $$      |__/  \ $$| $$$$\ $$|__/  \ $$| $$
// | $$$$$$$/| $$      | $$  | $$        /$$$$$$/| $$ $$ $$  /$$$$$$/| $$$$$$$
// | $$____/ | $$      | $$  | $$       /$$____/ | $$\ $$$$ /$$____/ |_____  $$
// | $$      | $$    $$| $$  | $$      | $$      | $$ \ $$$| $$       /$$  \ $$
// | $$      |  $$$$$$/|  $$$$$$/      | $$$$$$$$|  $$$$$$/| $$$$$$$$|  $$$$$$/
// |__/       \______/  \______/       |________/ \______/ |________/ \______/

#include "locomotivebehavior.h"
#include "ctrain_handler.h"
#include "sharedsectioninterface.h"

#define CLOCKWISE SharedSectionInterface::Direction::D1
#define COUNTERCLOCKWISE SharedSectionInterface::Direction::D2

// Contacts du tracé actuellement parcouru par la loco rouge.
#define LOCO_A_CONTACT_A 7
#define LOCO_A_CONTACT_B 16

// Contacts du tracé actuellement parcouru par la loco bleue.
#define LOCO_B_CONTACT_A 10
#define LOCO_B_CONTACT_B 19

void LocomotiveBehavior::run() {
  // Initialisation de la locomotive
  loco.allumerPhares();
  loco.demarrer();
  loco.afficherMessage("Ready!");

  /* A vous de jouer ! */

  // Vous pouvez appeler les méthodes de la section partagée comme ceci :
  // sharedSection->access(loco);
  // sharedSection->leave(loco);
  // sharedSection->stopAtStation(loco);

  while (true) {
    // On attend qu'une locomotive arrive sur le contact 1.
    // Pertinent de faire ça dans les deux threads? Pas sûr.
    if (loco.numero() == locoIds[1]) {
      if (this->locoDirs[1] == CLOCKWISE) {
        // Entrée en section partagée
        attendre_contact(LOCO_B_CONTACT_B);
        sharedSection->access(this->loco, this->locoDirs[1]);
        diriger_aiguillage(9, TOUT_DROIT, 0);
        diriger_aiguillage(8, TOUT_DROIT, 0);
        // Sortie de section partagée
        attendre_contact(LOCO_B_CONTACT_A);
        sharedSection->leave(this->loco, this->locoDirs[1]);

        if (locoDirs[0] == locoDirs[1]) {
          attendre_contact(3);
          sharedSection->release(this->loco);
        }

        attendre_contact(1);
        this->loco.inverserSens();
        this->locoDirs[1] = COUNTERCLOCKWISE;

      } else {
        // Entrée en section partagée
        attendre_contact(LOCO_B_CONTACT_A);
        sharedSection->access(this->loco, this->locoDirs[0]);
        diriger_aiguillage(9, TOUT_DROIT, 0);
        diriger_aiguillage(8, TOUT_DROIT, 0);

        // Sortie de section partagée
        attendre_contact(LOCO_B_CONTACT_B);
        sharedSection->leave(this->loco, this->locoDirs[0]);
        attendre_contact(1);
        this->loco.inverserSens();
        this->locoDirs[0] = CLOCKWISE;
      }
    } else {
      if (this->locoDirs[0] == CLOCKWISE) {
        // Entrée dans en section partagée
        attendre_contact(LOCO_A_CONTACT_B);
        sharedSection->access(this->loco, this->locoDirs[0]);
        diriger_aiguillage(9, DEVIE, 0);
        diriger_aiguillage(8, DEVIE, 0);
        // Sortie de section partagée
        attendre_contact(LOCO_A_CONTACT_A);
        sharedSection->leave(this->loco, this->locoDirs[0]);
      } else {
        // Entrée dans en section partagée
        attendre_contact(LOCO_A_CONTACT_A);
        sharedSection->access(this->loco, this->locoDirs[0]);
        diriger_aiguillage(8, DEVIE, 0);
        diriger_aiguillage(9, DEVIE, 0);
        // Sortie de section partagée
        attendre_contact(LOCO_A_CONTACT_B);
        sharedSection->leave(this->loco, this->locoDirs[0]);
      }
    }
  }
}

void LocomotiveBehavior::printStartMessage() {
  qDebug() << "[START] Thread de la loco" << loco.numero() << "lancé";
  loco.afficherMessage("Je suis lancée !");
}

void LocomotiveBehavior::printCompletionMessage() {
  qDebug() << "[STOP] Thread de la loco" << loco.numero()
           << "a terminé correctement";
  loco.afficherMessage("J'ai terminé");
}
