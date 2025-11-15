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
  LocomotiveBehavior(
      Locomotive &loco, std::shared_ptr<SharedSectionInterface> sharedSection,
      const std::vector<int> &locoIds,
      const std::vector<SharedSectionInterface::Direction> &locoDirs)
      : loco(loco), sharedSection(sharedSection), locoIds(locoIds),
        locoDirs(locoDirs) {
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
   * @brief Changer la direction d'une locomotive à un contact donné
   *
   * @param d référence sur la direction de la locomotive
   * @param l référence sur la locomotive à changer de direction
   * @param contact au niveau duquel la direction doit être modifiée
   **/
  void changerDirection(SharedSectionInterface::Direction &d, int contact);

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

  // Direction des locomotives
  std::vector<SharedSectionInterface::Direction> locoDirs;

  // Identifiants des locomotive
  std::vector<int> locoIds;
};

#endif // LOCOMOTIVEBEHAVIOR_H
