/**
 * @author Nolan Evard, Alberto de Sousa Lopes
 **/

#include "van.h"
#include "config.h"
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <ctime>
#include <pcosynchro/pcothread.h>
#include <vector>

BikingInterface *Van::binkingInterface = nullptr;
std::array<BikeStation *, NB_SITES_TOTAL> Van::stations{};

Van::Van(unsigned int _id) : id(_id), currentSite(DEPOT_ID) {}

void Van::run() {
  while (!PcoThread::thisThread()->stopRequested() /*TODO: clean stop*/) {
    loadAtDepot();
    for (unsigned int s = 0; s < NBSITES; ++s) {
      // Every iteration we must check if the van has to stop otherwise it will
      // by going through every site before stopping
      if (PcoThread::thisThread()->stopRequested())
        break;
      driveTo(s);
      balanceSite(s);
    }
    // Same as before, before going to depot we need to check if the van has to
    // stop.
    if (PcoThread::thisThread()->stopRequested())
      break;
    returnToDepot();
  }
  log("Van s'arrête proprement");
}

void Van::setInterface(BikingInterface *_binkingInterface) {
  binkingInterface = _binkingInterface;
}

void Van::setStations(
    const std::array<BikeStation *, NB_SITES_TOTAL> &_stations) {
  stations = _stations;
}

void Van::log(const QString &msg) const {
  if (binkingInterface) {
    binkingInterface->consoleAppendText(0, msg);
  }
}

void Van::driveTo(unsigned int _dest) {
  if (currentSite == _dest)
    return;

  unsigned int travelTime = randomTravelTimeMs();
  if (binkingInterface) {
    binkingInterface->vanTravel(currentSite, _dest, travelTime);
  }

  currentSite = _dest;
}

void Van::loadAtDepot() {
  driveTo(DEPOT_ID);

  // TODO: implement this method. If possible, load at least 2 bikes

  // Get 0, 1 or 2 bikes from DEPOT
  int nbBikesToTake = std::min((size_t)2, stations[DEPOT_ID]->nbBikes());
  std::vector<Bike *> loadedBikes = stations[DEPOT_ID]->getBikes(nbBikesToTake);

  // Put bikes in the van
  this->cargo.insert(cargo.end(), loadedBikes.begin(), loadedBikes.end());

  if (binkingInterface) {
    binkingInterface->setBikes(DEPOT_ID, stations[DEPOT_ID]->nbBikes());
  }
}

void Van::balanceSite(unsigned int _site) {
  // TODO: implement this method
  size_t nbBikesAtSite = stations[_site]->nbBikes();
  // Nb bikes in Van (a in the formula)
  size_t nbBikesInVan = cargo.size();

  if (nbBikesAtSite > (BORNES - 2)) {
    // Load min(Vi − (B − 2), 4 − a) bikes in the van
    int c =
        std::min((nbBikesAtSite - (BORNES - 2)), (VAN_CAPACITY - nbBikesInVan));
    std::vector<Bike *> loadedBikes = stations[_site]->getBikes(c);

    this->cargo.insert(cargo.end(), loadedBikes.begin(), loadedBikes.end());
  } else if (nbBikesAtSite < (BORNES - 2)) {
    // Amount of bikes to drop at site
    int c = std::min(((BORNES - 2) - nbBikesAtSite), nbBikesInVan);
    int nbBikesDropped = 0;
    Bike *temp_bike = nullptr;

    for (size_t t = 0; t < Bike::nbBikeTypes; t++) {
      if (stations[_site]->countBikesOfType(t) == 0 &&
          (temp_bike = takeBikeFromCargo(t)) != nullptr) {
        stations[_site]->putBike(temp_bike);
        ++nbBikesDropped;
        // If the right amount of bike has been dropped, exit loop
        if (nbBikesDropped == c) {
          break;
        }
      }
    }
    // Drop random type of bike until the number of bike to drop is reached or
    // van is empty
    while ((nbBikesDropped < c) && (cargo.size() > 0)) {
      stations[_site]->putBike(cargo.back());
      cargo.pop_back();
      ++nbBikesDropped;
    }
  }
  if (binkingInterface) {
    binkingInterface->setBikes(
        _site, stations[_site]->nbBikes()); // Keep somewhere for GUI
  }
}

void Van::returnToDepot() {
  driveTo(DEPOT_ID);
  // TODO: implement this method. If the van carries bikes, then leave them

  // Drop all bikes to DEPOT
  if (cargo.size() > 0) {
    stations[DEPOT_ID]->addBikes(cargo);
    // Empty van
    cargo.clear();
  }
  if (binkingInterface) {
    binkingInterface->setBikes(DEPOT_ID, stations[DEPOT_ID]->nbBikes());
  }
}

Bike *Van::takeBikeFromCargo(size_t type) {
  for (size_t i = 0; i < cargo.size(); ++i) {
    if (cargo[i]->bikeType == type) {
      Bike *bike = cargo[i];
      cargo[i] = cargo.back();
      cargo.pop_back();
      return bike;
    }
  }
  return nullptr;
}
