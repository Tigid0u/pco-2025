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

// Les valeurs espérée lorsqu'une des locomotives rentre dans access(), leave() ou release()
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
    this->orderLocoALR = 0;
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
    if (this->locoErrors[loco.numero()] != EXP_ACCESS) this->orderLocoALR++;
    this->locoErrors[loco.numero()]++;

    this->accessingLocoDir = d;
    this->accessingLocoID = loco.numero();
    if (free) {
      this->free = false;
      mutex.release();
    } else {
      this->isAlocoWaiting = true;
      this->waitingLocoDir = d;
      loco.arreter();
      mutex.release();
      sync.acquire();
      loco.demarrer();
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
    if (this->locoErrors[loco.numero()] != EXP_LEAVE) this->orderLocoALR++;
    this->locoErrors[loco.numero()]++;

    if (loco.numero() == this->accessingLocoID){
        // Check si la loco qui leave() va dans la même direction que lorsqu'elle est
        // rentrée dans le trançon partagé
        if (this->accessingLocoDir != d) {
            this->orderLocoALR++;
        }
    } else {
        // leave() peut pas se faire appeler par une locomotive qui n'a pas appeler access()
        this->orderLocoALR++;
    }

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

    // La structure map initialise à "0" les nouvelles entrées
    if (this->locoErrors[loco.numero()] != EXP_RELEASE) this->orderLocoALR++;
    this->locoErrors[loco.numero()] = EXP_RELEASE;

    if (isAlocoWaiting) {
      free = true;
      isAlocoWaiting = false;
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
    return this->orderLocoALR;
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
  std::map<int, int> locoErrors;

  /* L'ordre dont doit se faire les appels aux fonctions :
   * Access()->Leave()->Release()
   *    0    ->   1   ->   2
   */
  int orderLocoALR;
  /* Va être utilisé pour vérifier si la locomotive qui leave() va dans la même direction
   * que lorsqu'elle est rentré
   */
  Direction accessingLocoDir;
  int accessingLocoID;
};

#endif // SHAREDSECTION_H
