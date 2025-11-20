//  /$$$$$$$   /$$$$$$   /$$$$$$         /$$$$$$   /$$$$$$   /$$$$$$  /$$$$$$$
// | $$__  $$ /$$__  $$ /$$__  $$       /$$__  $$ /$$$_  $$ /$$__  $$| $$____/
// | $$  \ $$| $$  \__/| $$  \ $$      |__/  \ $$| $$$$\ $$|__/  \ $$| $$
// | $$$$$$$/| $$      | $$  | $$        /$$$$$$/| $$ $$ $$  /$$$$$$/| $$$$$$$
// | $$____/ | $$      | $$  | $$       /$$____/ | $$\ $$$$ /$$____/ |_____  $$
// | $$      | $$    $$| $$  | $$      | $$      | $$ \ $$$| $$       /$$  \ $$
// | $$      |  $$$$$$/|  $$$$$$/      | $$$$$$$$|  $$$$$$/| $$$$$$$$|  $$$$$$/
// |__/       \______/  \______/       |________/ \______/ |________/ \______/

#ifndef SHAREDSECTION_H
#define SHAREDSECTION_H

#include <QDebug>

#include <pcosynchro/pcosemaphore.h>

#ifdef USE_FAKE_LOCO
#include "fake_locomotive.h"
#else
#include "locomotive.h"
#endif

#ifndef USE_FAKE_LOCO
#include "ctrain_handler.h"
#endif

#include "sharedsectioninterface.h"

/**
 * @brief La classe SharedSection implémente l'interface SharedSectionInterface
 * qui propose les méthodes liées à la section partagée.
 */
class SharedSection final : public SharedSectionInterface {
public:
  /**
   * @brief SharedSection Constructeur de la classe qui représente la section
   * partagée. Initialisez vos éventuels attributs ici, sémaphores etc.
   */
  SharedSection() {
    // TODO
    this->free = true;
    this->isAlocoWaiting = false;
  }

  /**
   * @brief Request access to the shared section
   * @param Locomotive who asked access
   * @param Direction of the locomotive
   */
  void access(Locomotive &loco, Direction d) override {
    // TODO
    mutex.acquire();
    if (free) {
      this->free = false;
      mutex.release();
    } else {
      this->isAlocoWaiting = true;
      loco.arreter();
      this->waitingLoco = loco;
      this->waitingLocoDir = d;
      mutex.release();
      sync.acquire();
      // TODO refactor pour éviter de conserver un copie de la loco (utiliser un
      // pointeur si besoin pour éviter les bugs) et redémarrer la loco ici
      // plutot que dans release
    }
  }

  /**
   * @brief Notify the shared section that a Locomotive has left (not freed
   * yed).
   * @param Locomotive who left
   * @param Direction of the locomotive
   */
  void leave(Locomotive &loco, Direction d) override {
    // TODO
    mutex.acquire();
    if (isAlocoWaiting) {
      if (waitingLocoDir != d) {
        // Locos are going the opposite direction ==> free the waiting loco
        // directly
        mutex.release();
        release(loco);
      } else {
        mutex.release();
      }
    } else {
      // No waiting loco, the shared section is now free
      free = true;
      mutex.release();
    }
  }

  /**
   * @brief Notify the shared section that it can now be accessed again (freed).
   * @param Locomotive who sent the notification
   */
  void release(Locomotive &loco) override {
    // TODO
    mutex.acquire();
    if (isAlocoWaiting) {
      isAlocoWaiting = false;
      // If an emergency_stop has been trigerred, the loco must not restart
      if (!emergency_stop) {
        this->waitingLoco.demarrer();
        free = true;
      }
      sync.release();
    }
    mutex.release();
  }

  /**
   * @brief Stop all locomotives to access this shared section
   */
  void stopAll() override {
    // TODO
    emergency_stop = true;
  }

  /**
   * @brief Return nbErrors
   * @return nbErrors
   */
  int nbErrors() override {
    // TODO
    return 0;
  }

private:
  /*
   * Vous êtes libres d'ajouter des méthodes ou attributs
   * pour implémenter la section partagée.
   */
  PcoSemaphore mutex{1};
  PcoSemaphore sync{0};
  bool free, isAlocoWaiting;
  Locomotive waitingLoco;
  Direction waitingLocoDir;
  bool emergency_stop = false;
};

#endif // SHAREDSECTION_H
