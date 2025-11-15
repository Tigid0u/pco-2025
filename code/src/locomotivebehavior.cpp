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

// Contacts en amont de la sections partagée pour le tracé de la locomotive A
#define LOCO_A_CONTACT_A 7
#define LOCO_A_CONTACT_B 23

// Contacts en amont de la sections partagée pour le tracé de la locomotive B
#define LOCO_B_CONTACT_A 4
#define LOCO_B_CONTACT_B 19

#define CHANGE_DIRECTION_INTERVAL 3

void LocomotiveBehavior::run() {
  // Initialisation de la locomotive
  loco.allumerPhares();
  loco.demarrer();
  loco.afficherMessage("Ready!");

  int counter = 1;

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

        // Si les deux locomotives vont dans la même direction on attend avant
        // de libérer la locomotive qui attend.
        if (locoDirs[0] == locoDirs[1]) {
          attendre_contact(3);
          sharedSection->release(this->loco);
        }
        // Si les deux loco ne vont pas dans le même sens on libère l'autre
        // locomotive directement.
        else {
          sharedSection->release(this->loco);
        }

      } else {
        // Entrée en section partagée
        attendre_contact(LOCO_B_CONTACT_A);
        sharedSection->access(this->loco, this->locoDirs[0]);
        diriger_aiguillage(9, TOUT_DROIT, 0);
        diriger_aiguillage(8, TOUT_DROIT, 0);

        // Sortie de section partagée
        attendre_contact(LOCO_B_CONTACT_B);
        sharedSection->leave(this->loco, this->locoDirs[0]);

        // Si les deux locomotives vont dans la même direction on attend avant
        // de libérer la locomotive qui attend.
        if (locoDirs[0] == locoDirs[1]) {
          attendre_contact(21);
          sharedSection->release(this->loco);
        }
        // Si les deux loco ne vont pas dans le même sens on libère l'autre
        // locomotive directement.
        else {
          sharedSection->release(this->loco);
        }
      }
      // On change de temps en temps au niveau du contact numéro 1.
      if (counter % CHANGE_DIRECTION_INTERVAL == 0) {
        changerDirection(locoDirs[1], 1);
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

        // Si les deux locomotives vont dans la même direction on attend avant
        // de libérer la locomotive qui attend.
        if (locoDirs[0] == locoDirs[1]) {
          attendre_contact(6);
          sharedSection->release(this->loco);
        }
        // Si les deux loco ne vont pas dans le même sens on libère l'autre
        // locomotive directement.
        else {
          sharedSection->release(this->loco);
        }

      } else {
        // Entrée dans en section partagée
        attendre_contact(LOCO_A_CONTACT_A);
        sharedSection->access(this->loco, this->locoDirs[0]);
        diriger_aiguillage(8, DEVIE, 0);
        diriger_aiguillage(9, DEVIE, 0);
        // Sortie de section partagée
        attendre_contact(LOCO_A_CONTACT_B);
        sharedSection->leave(this->loco, this->locoDirs[0]);

        // Si les deux locomotives vont dans la même direction on attend avant
        // de libérer la locomotive qui attend.
        if (locoDirs[0] == locoDirs[1]) {
          attendre_contact(24);
          sharedSection->release(this->loco);
        }
        // Si les deux loco ne vont pas dans le même sens on libère l'autre
        // locomotive directement.
        else {
          sharedSection->release(this->loco);
        }
      }
      // On change de temps en temps au niveau du contact numéro 1.
      if (counter % CHANGE_DIRECTION_INTERVAL == 0) {
        changerDirection(locoDirs[0], 25);
      }
    }
    ++counter;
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

void LocomotiveBehavior::changerDirection(SharedSectionInterface::Direction &d,
                                          int contact) {
  attendre_contact(contact);
  this->loco.inverserSens();

  d = (d == CLOCKWISE) ? COUNTERCLOCKWISE : CLOCKWISE;
}
