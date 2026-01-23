/*  _____   _____ ____    ___   ___ ___  ____
 * |  __ \ / ____/ __ \  |__ \ / _ \__ \| ____|
 * | |__) | |   | |  | |    ) | | | | ) || |___
 * |  ___/| |   | |  | |   / /| | | |/ / |____|
 * | |    | |___| |__| |  / /_| |_| / /_  ____|
 * |_|     \_____\____/  |____|\___/____||_____|
 */
// Modifications à faire dans le fichier

#include "pcosalon.h"

#include <pcosynchro/pcothread.h>

#include <iostream>

PcoSalon::PcoSalon(GraphicSalonInterface *interface, unsigned int capacity)
    : _interface(interface), capacity(capacity) {
  // TODO
  this->waitingChairs.resize(capacity, 0);
}

/********************************************
 * Méthodes de l'interface pour les clients *
 *******************************************/
bool PcoSalon::accessSalon(unsigned clientId) {
  // TODO
  monitorIn();
  if (nbClientsInWaitingChairs < capacity && !closeBarberShop) {

    ++nbClientsInWaitingChairs;
    animationClientAccessEntrance(clientId);
    waitingChairs[nextAvailableChair] = clientId;
    nextAvailableChair = (nextAvailableChair + 1) % capacity;
    std::cout << "Nombre de clients sur les chaise = "
              << nbClientsInWaitingChairs << std::endl;
    std::cout << "capacity = " << capacity << std::endl;

    // Wake up barber if sleeping
    if (isBarberSleeping) {
      isBarberSleeping = false;
      animationWakeUpBarber();
      signal(barberSleeping);
    }
    if (isWorkChairOccupied) {
      animationClientSitOnChair(clientId, nextAvailableChair);
      wait(waitingChairsNotFull);
    }
    isWorkChairOccupied = true;
  } else {
    monitorOut();
    return false;
  }
  monitorOut();
  return true;
}

void PcoSalon::goForHairCut(unsigned clientId) {
  // TODO
  monitorIn();
  animationClientSitOnWorkChair(clientId);
  monitorOut();
  // Wait for the barber to be ready for the haircut
  semWaitForClientAtChair.release();
  semWaitForBarberAtChair.acquire();

  monitorIn();
  wait(hairCutDone);
  monitorOut();
}

void PcoSalon::waitingForHairToGrow(unsigned clientId) {
  // TODO
  monitorIn();
  animationClientWaitForHairToGrow(clientId);
  monitorOut();
}

void PcoSalon::walkAround(unsigned clientId) {
  // TODO
  monitorIn();
  animationClientWalkAround(clientId);
  monitorOut();
}

void PcoSalon::goHome(unsigned clientId) {
  // TODO
  monitorIn();
  animationClientGoHome(clientId);
  monitorOut();
}

/********************************************
 * Méthodes de l'interface pour le barbier  *
 *******************************************/
unsigned int PcoSalon::getNbClient() {
  // TODO
  return nbClientsInWaitingChairs;
}

void PcoSalon::goToSleep() {
  // TODO
  monitorIn();
  animationBarberGoToSleep();
  isBarberSleeping = true;
  wait(barberSleeping);
  monitorOut();
}

void PcoSalon::pickNextClient() {
  // TODO
  monitorIn();
  if (nbClientsInWaitingChairs > 0) {
    unsigned clientId = waitingChairs[nextClientToServe];
    nextClientToServe = (nextClientToServe + 1) % capacity;
    --nbClientsInWaitingChairs;

    signal(waitingChairsNotFull);
  } else {
    isWorkChairOccupied = false;
  }
  monitorOut();
}

void PcoSalon::waitClientAtChair() {
  // TODO
  semWaitForBarberAtChair.release();
  semWaitForClientAtChair.acquire();
}

void PcoSalon::beautifyClient() {
  // TODO
  monitorIn();
  animationBarberCuttingHair();
  signal(hairCutDone);
  monitorOut();
}

/********************************************
 *    Méthodes générales de l'interface     *
 *******************************************/
bool PcoSalon::isInService() {
  // TODO
  monitorIn();
  bool isService = closeBarberShop;
  monitorOut();
  return !isService;
}

void PcoSalon::endService() {
  // TODO
  monitorIn();
  closeBarberShop = true;
  monitorOut();
}

/********************************************
 *   Méthodes privées pour les animations   *
 *******************************************/

template <typename F> void PcoSalon::animationCall(F &&f) {
#if PCO_USE_HOARE_MONITOR
  monitorOut();
  f();
  monitorIn();
#else
  _mutex.unlock();
  f();
  _mutex.lock();
#endif
}

void PcoSalon::animationClientAccessEntrance(unsigned clientId) {
  animationCall([&] { _interface->clientAccessEntrance(clientId); });
}

void PcoSalon::animationClientSitOnChair(unsigned clientId,
                                         unsigned clientSitNb) {
  animationCall([&] { _interface->clientSitOnChair(clientId, clientSitNb); });
}

void PcoSalon::animationClientSitOnWorkChair(unsigned clientId) {
  animationCall([&] { _interface->clientSitOnWorkChair(clientId); });
}

void PcoSalon::animationClientWaitForHairToGrow(unsigned clientId) {
  animationCall([&] { _interface->clientWaitHairToGrow(clientId, true); });
}

void PcoSalon::animationClientWalkAround(unsigned clientId) {
  animationCall([&] { _interface->clientWalkAround(clientId); });
}

void PcoSalon::animationBarberGoToSleep() {
  animationCall([&] { _interface->barberGoToSleep(); });
}

void PcoSalon::animationWakeUpBarber() {
  animationCall([&] { _interface->clientWakeUpBarber(); });
}

void PcoSalon::animationBarberCuttingHair() {
  animationCall([&] { _interface->barberCuttingHair(); });
}

void PcoSalon::animationClientGoHome(unsigned clientId) {
  animationCall([&] { _interface->clientWaitHairToGrow(clientId, false); });
}
