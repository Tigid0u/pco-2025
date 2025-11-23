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
#include <pcosynchro/pcothread.h>

#ifdef USE_FAKE_LOCO
#include "fake_locomotive.h"
#else
#include "locomotive.h"
#endif

#ifndef USE_FAKE_LOCO
#include "ctrain_handler.h"
#endif

#include "sharedsectioninterface.h"

// Les valeurs espérée lorsqu'une des locomotives rentre dans access(), leave()
// ou release()
#define EXP_ACCESS 0
#define EXP_LEAVE 1
#define EXP_RELEASE 2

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
    this->cptErrors = 0;
  }

  /**
   * @brief Request access to the shared section
   * @param Locomotive who asked access
   * @param Direction of the locomotive
   */
  void access(Locomotive &loco, Direction d) override {
    // TODO
    mutex.acquire();

    // La structure map initialise à "0" les nouvelles entrées
    if (this->locoOrderALR[loco.numero()] != EXP_ACCESS) {
      this->cptErrors++;
      mutex.release();
      return;
    }
    // Mise à jour du compteur qui nous permets de vérifier l'ordre
    // des appels aux fonctions : access(), leave() et release()
    this->locoOrderALR[loco.numero()]++;
    this->accessingLocoDir[loco.numero()] = d;

    if (free) {
      this->free = false;
      mutex.release();
    } else {
      this->isAlocoWaiting = true;
      this->waitingLocoDir = d;
      loco.arreter();
      mutex.release();
      sync.acquire();
      // Attente pour ne pas que les passagers aient des hauts le coeur
      PcoThread::usleep(1000000);
      // If an emergency_stop occurred the loco waiting should not be restarted
      if (!emergency_stop) {
        loco.demarrer();
      }
      // Release the shared mutex (shared with release function)
      mutex.release();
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

    // La structure map initialise à "0" les nouvelles entrées
    if (this->locoOrderALR[loco.numero()] != EXP_LEAVE ||
        this->accessingLocoDir[loco.numero()] != d) {
      this->cptErrors++;
      mutex.release();
      return;
    }
    // Mise à jour du compteur qui nous permets de vérifier l'ordre
    // des appels aux fonctions : access(), leave() et release()
    this->locoOrderALR[loco.numero()]++;

    if (isAlocoWaiting) {
      if (waitingLocoDir != d) {
        // Locos are going the opposite direction ==> release the waiting loco
        // directly
        isAlocoWaiting = false;
        sync.release();
        // We voluntarily don't release the mutex before releasing the waiting
        // loco because we wan't the waiting loco thread to start itself back
        // while beeing protected by the mutex to avoid having an impredictible
        // time in between the time we release that thread and the time the loco
        // really starts back.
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

    // La structure map initialise à "0" les nouvelles entrées
    if (this->locoOrderALR[loco.numero()] != EXP_RELEASE) {
      this->cptErrors++;
      mutex.release();
      return;
    }
    // Mise à jour du compteur qui nous permets de vérifier l'ordre
    // des appels aux fonctions : access(), leave() et release().
    // On reprend une valeur initiale arrivé à la fin de la chaîne
    this->locoOrderALR[loco.numero()] = EXP_ACCESS;

    if (isAlocoWaiting) {
      isAlocoWaiting = false;
      sync.release();
      // We voluntarily don't release the mutex before releasing the waiting
      // loco because we wan't the waiting loco thread to start itself back
      // while beeing protected by the mutex to avoid having an impredictible
      // time in between the time we release that thread and the time the loco
      // really starts back.
    } else {
      mutex.release();
    }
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
    mutex.acquire();
    int errors = this->cptErrors;
    mutex.release();
    return errors;
  }

private:
  /*
   * Vous êtes libres d'ajouter des méthodes ou attributs
   * pour implémenter la section partagée.
   */
  PcoSemaphore mutex{1};
  PcoSemaphore sync{0};
  bool free, isAlocoWaiting;
  Direction waitingLocoDir;
  bool emergency_stop = false;

  /* Conteneur permettant de savoir si l'ordre des appels aux fonctions
   * access(), leave() et release() a bien été respecté Schéma des valeurs a
   * vérifier lors de l'entrée dans l'une des fonctions :
   *               Access()->Leave()->Release()
   * locoOrderALR =   0    ->   1   ->   2
   */
  std::map<int, int> locoOrderALR;

  int cptErrors;

  /* Va être utilisé pour vérifier si la locomotive qui leave() va dans la même
   * direction que lorsqu'elle a access()
   */
  std::map<int, Direction> accessingLocoDir;
};

#endif // SHAREDSECTION_H
