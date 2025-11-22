//  /$$$$$$$   /$$$$$$   /$$$$$$         /$$$$$$   /$$$$$$   /$$$$$$  /$$$$$$$
// | $$__  $$ /$$__  $$ /$$__  $$       /$$__  $$ /$$$_  $$ /$$__  $$| $$____/
// | $$  \ $$| $$  \__/| $$  \ $$      |__/  \ $$| $$$$\ $$|__/  \ $$| $$
// | $$$$$$$/| $$      | $$  | $$        /$$$$$$/| $$ $$ $$  /$$$$$$/| $$$$$$$
// | $$____/ | $$      | $$  | $$       /$$____/ | $$\ $$$$ /$$____/ |_____  $$
// | $$      | $$    $$| $$  | $$      | $$      | $$ \ $$$| $$       /$$  \ $$
// | $$      |  $$$$$$/|  $$$$$$/      | $$$$$$$$|  $$$$$$/| $$$$$$$$|  $$$$$$/
// |__/       \______/  \______/       |________/ \______/ |________/ \______/

#include "ctrain_handler.h"

#include "locomotive.h"
#include "locomotivebehavior.h"
#include "sharedsection.h"
#include "sharedsectioninterface.h"

// Locomotives :
// Vous pouvez changer les vitesses initiales, ou utiliser la fonction
// loco.fixerVitesse(vitesse); Laissez les numéros des locos à 0 et 1 pour ce
// laboratoire

// Locomotive A
static Locomotive
    locoA(7 /* Numéro (pour commande trains sur maquette réelle) */,
          7 /* Vitesse */);
// Locomotive B
static Locomotive
    locoB(42 /* Numéro (pour commande trains sur maquette réelle) */,
          9 /* Vitesse */);

// Création de la section partagée
std::shared_ptr<SharedSectionInterface> sharedSection =
    std::make_shared<SharedSection>();

// Arret d'urgence
void emergency_stop() {
  /* TODO */

  // Stoppe toutes les locomotives qui attendent d’accéder à la section partagée
  sharedSection->stopAll();

  locoA.arreter();
  locoB.arreter();
  locoA.fixerVitesse(0);
  locoB.fixerVitesse(0);

  afficher_message("\nSTOP!");
}

// Fonction principale
int cmain() {
  /************
   * Maquette *
   ************/

  // Choix de la maquette (A ou B)
  selection_maquette(MAQUETTE_A /*MAQUETTE_B*/);

  /**********************************
   * Initialisation des aiguillages *
   **********************************/

  // Initialisation des aiguillages
  // Positiion de base donnée comme exemple, vous pouvez la changer comme bon
  // vous semble Vous devrez utiliser cette fonction pour la section partagée
  // pour aiguiller les locos sur le bon parcours (par exemple à la sortie de la
  // section partagée) vous pouvez l' appeler depuis vos thread des locos par
  // ex.
  diriger_aiguillage(1, TOUT_DROIT, 0);
  diriger_aiguillage(2, DEVIE, 0);
  diriger_aiguillage(3, DEVIE, 0);
  diriger_aiguillage(4, TOUT_DROIT, 0);
  diriger_aiguillage(5, TOUT_DROIT, 0);
  diriger_aiguillage(6, TOUT_DROIT, 0);
  diriger_aiguillage(7, DEVIE, 0);
  diriger_aiguillage(8, DEVIE, 0);
  diriger_aiguillage(9, DEVIE, 0);
  diriger_aiguillage(10, DEVIE, 0);
  diriger_aiguillage(11, TOUT_DROIT, 0);
  diriger_aiguillage(12, TOUT_DROIT, 0);
  diriger_aiguillage(13, TOUT_DROIT, 0);
  diriger_aiguillage(14, DEVIE, 0);
  diriger_aiguillage(15, DEVIE, 0);
  diriger_aiguillage(16, DEVIE, 0);
  diriger_aiguillage(17, TOUT_DROIT, 0);
  diriger_aiguillage(18, TOUT_DROIT, 0);
  diriger_aiguillage(19, TOUT_DROIT, 0);
  diriger_aiguillage(20, DEVIE, 0);
  diriger_aiguillage(21, DEVIE, 0);
  diriger_aiguillage(22, TOUT_DROIT, 0);
  diriger_aiguillage(23, TOUT_DROIT, 0);
  diriger_aiguillage(24, TOUT_DROIT, 0);

  // diriger_aiguillage(/*NUMERO*/, /*TOUT_DROIT | DEVIE*/, /*0*/);

  /*********************************************
   * Position et direction de départ des locos *
   *********************************************/

  // Loco A - Position de départ
  locoA.fixerPosition(34, 5);

  // Loco B - Position de départ
  locoB.fixerPosition(31, 1);

  // Loco A - Direction de départ
  SharedSectionInterface::Direction dirLocoA = CLOCKWISE;

  // Loco b - Direction de départ
  SharedSectionInterface::Direction dirLocoB = COUNTERCLOCKWISE;
  locoB.inverserSens();

  /***********
   * Message *
   **********/

  // Affiche un message dans la console de l'application graphique
  afficher_message("Hit play to start the simulation...");

  /*********************
   * Threads des locos *
   ********************/

  /****************************************************
   * Définition des tracés et section(s) criritque(s) *
   ****************************************************/

  // Loco A - points d'entrées dans la section critique:
  PointEntreeSC ap1 = {32, 25};
  PointEntreeSC ap2 = {7, 14};

  // Loco B - points d'entrées dans la section critique:
  PointEntreeSC bp1 = {28, 22};
  PointEntreeSC bp2 = {4, 10};

  // Loco A - modifications aiguillages
  std::vector<ModifAiguillage> modifsLocoA = {{15, DEVIE}, {8, DEVIE}};

  // Loco B - modifications aiguillages
  std::vector<ModifAiguillage> modifsLocoB = {{15, TOUT_DROIT},
                                              {8, TOUT_DROIT}};

  // Loco A (tracé A) - section partagée
  SectionPartagee sectionA = {{ap1, ap2}, {modifsLocoA}};

  // Loco B (tracé B) - section partagée
  SectionPartagee sectionB = {{bp1, bp2}, {modifsLocoB}};

  // Loco A - Tracé A
  Trace traceA = {sectionA, 5, 2};

  // Loco B - Tracé B
  Trace traceB = {sectionB, 30, 2};

  // Création du thread pour la loco 0
  std::unique_ptr<Launchable> locoBehaveA =
      std::make_unique<LocomotiveBehavior>(
          locoA, sharedSection, traceA, dirLocoA /*, autres paramètres ...*/);
  // Création du thread pour la loco 1
  std::unique_ptr<Launchable> locoBehaveB =
      std::make_unique<LocomotiveBehavior>(
          locoB, sharedSection, traceB, dirLocoB /*, autres paramètres ...*/);

  // Lanchement des threads
  afficher_message(qPrintable(
      QString("Lancement thread loco A (numéro %1)").arg(locoA.numero())));
  locoBehaveA->startThread();
  afficher_message(qPrintable(
      QString("Lancement thread loco B (numéro %1)").arg(locoB.numero())));
  locoBehaveB->startThread();

  // Attente sur la fin des threads
  locoBehaveA->join();
  locoBehaveB->join();

  // Fin de la simulation
  mettre_maquette_hors_service();

  return EXIT_SUCCESS;
}
