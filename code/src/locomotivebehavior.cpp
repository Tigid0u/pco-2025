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

void LocomotiveBehavior::run() {
  int indexEntreeSC, indexSortieSC, indexSC = 0;
  unsigned int compteurSens = 0;
  SectionPartagee sp = trace.sectionPartagees.front();

  // Initialisation de la locomotive
  loco.allumerPhares();
  loco.demarrer();
  loco.afficherMessage("Ready!");

  while (true) {
    // Mise à jour de la section partagée.
    sp = trace.sectionPartagees.at(indexSC);
    // Dans SectionPartagee on a deux point d'entrée, il faut donc adapter le
    // point d'entrée et de sortie en fonction de la direction de la loco
    if (directionLoco == CLOCKWISE) {
      indexEntreeSC = 0;
      indexSortieSC = 1;
    } else {
      indexEntreeSC = 1;
      indexSortieSC = 0;
    }

    // Attendre l'entrée de la SC
    attendre_contact(sp.pointEntrees[indexEntreeSC].contactInterne);

    // Demander l'accès à la section critique
    sharedSection->access(this->loco, this->directionLoco);

    // Modifications des aiguillages pour que la loco reste sur le bon tracé
    for (ModifAiguillage m : sp.aiguillages) {
      diriger_aiguillage(m.noAiguillage, m.position, 0);
    }

    // Attendre la sortie physique de la SC
    attendre_contact(sp.pointEntrees[indexSortieSC].contactInterne);

    // Annoncer le départ de la SC
    sharedSection->leave(this->loco, this->directionLoco);

    // Attendre d'être assez éloigné de la SC pour release la SC. Note: si les
    // locos vont dans des sens opposé ceci a aucun effet car la loco en attente
    // est relâchée lors de l'appel à leave.
    attendre_contact(sp.pointEntrees[indexSortieSC].contactExterne);
    sharedSection->release(this->loco);

    // Vérifier le changement de sens
    ++compteurSens;
    if (compteurSens % trace.moduloChangerSens == 0) {
      attendre_contact(trace.changementSens);
      this->directionLoco =
          (this->directionLoco == CLOCKWISE) ? COUNTERCLOCKWISE : CLOCKWISE;
      this->loco.inverserSens();
    }

    // Recherche de l'index de la prochaine section critique
    // Source: ChatGPT pour le calcul des index
    if (this->directionLoco == CLOCKWISE) {
      // On veut la prochaine SC
      indexSC = (indexSC + 1) % trace.sectionPartagees.size();
    } else {
      // On veut la SC précédente
      indexSC = (indexSC - 1 + trace.sectionPartagees.size()) %
                trace.sectionPartagees.size();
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
