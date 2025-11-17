//  /$$$$$$$   /$$$$$$   /$$$$$$         /$$$$$$   /$$$$$$   /$$$$$$  /$$$$$$$
// | $$__  $$ /$$__  $$ /$$__  $$       /$$__  $$ /$$$_  $$ /$$__  $$| $$____/
// | $$  \ $$| $$  \__/| $$  \ $$      |__/  \ $$| $$$$\ $$|__/  \ $$| $$
// | $$$$$$$/| $$      | $$  | $$        /$$$$$$/| $$ $$ $$  /$$$$$$/| $$$$$$$
// | $$____/ | $$      | $$  | $$       /$$____/ | $$\ $$$$ /$$____/ |_____  $$
// | $$      | $$    $$| $$  | $$      | $$      | $$ \ $$$| $$       /$$  \ $$
// | $$      |  $$$$$$/|  $$$$$$/      | $$$$$$$$|  $$$$$$/| $$$$$$$$|  $$$$$$/
// |__/       \______/  \______/       |________/ \______/ |________/ \______/

#ifndef LOCOMOTIVEBEHAVIOR_H
#define LOCOMOTIVEBEHAVIOR_H

#include "launchable.h"
#include "locomotive.h"
#include "sharedsectioninterface.h"
#include <vector>

#define CLOCKWISE SharedSectionInterface::Direction::D1
#define COUNTERCLOCKWISE SharedSectionInterface::Direction::D2

/* Utility structs */

// Représente un point d'entrée d'une section partagée
struct PointEntreeSC {
  // Contact utilisé pour le relachement de la loco en attente.
  int contactExterne;
  // Entrée physique de la section partagée
  int contactInterne;
};

// Représente une modification à apporter à un aiguillage.
struct ModifAiguillage {
  int noAiguillage;
  // Soit DEVIE, soit TOUT_DROIT (define dans ctrain_handler)
  int position;
};

// Représente une section partagée
struct SectionPartagee {
  struct PointEntreeSC pointEntrees[2];
  // Aiguillages à modifier pour que la locomotive suive la bonne trajectoire
  // Ici on utilise un vector car il se peut qu'il y ait un nombre variable
  // d'aiguillages à modifier.
  std::vector<struct ModifAiguillage> aiguillages;
};

// Représente un tracé == le chemin suivit par une locomotive
struct Trace {
  // Un tracé peut avoir un certain nombre de sections partagées => vector
  std::vector<SectionPartagee> sectionPartagees;
  // Contact sur lequel la locomotive suivant le tracé change de sens de temps
  // en temps.
  int changementSens;

  // Nombre de tours avant de changer de sens
  int moduloChangerSens;
};

/**
 * @brief La classe LocomotiveBehavior représente le comportement d'une
 * locomotive
 */
class LocomotiveBehavior : public Launchable {
public:
  /*!
   * \brief locomotiveBehavior Constructeur de la classe
   * \param loco la locomotive dont on représente le comportement
   */
  LocomotiveBehavior(Locomotive &loco,
                     std::shared_ptr<SharedSectionInterface> sharedSection,
                     Trace trace,
                     SharedSectionInterface::Direction directionDeDepart)
      : loco(loco), sharedSection(sharedSection), trace(trace),
        directionLoco(directionDeDepart) {
    // Eventuel code supplémentaire du constructeur
  }

protected:
  /*!
   * \brief run Fonction lancée par le thread, représente le comportement de la
   * locomotive
   */
  void run() override;

  /*!
   * \brief printStartMessage Message affiché lors du démarrage du thread
   */
  void printStartMessage() override;

  /*!
   * \brief printCompletionMessage Message affiché lorsque le thread a terminé
   */
  void printCompletionMessage() override;

  /**
   * @brief loco La locomotive dont on représente le comportement
   */
  Locomotive &loco;

  /**
   * @brief sharedSection Pointeur sur la section partagée
   */
  std::shared_ptr<SharedSectionInterface> sharedSection;

  /*
   * Vous êtes libres d'ajouter des méthodes ou attributs
   *
   * Par exemple la priorité ou le parcours
   */
  Trace trace;

  SharedSectionInterface::Direction directionLoco;
};

#endif // LOCOMOTIVEBEHAVIOR_H
