/**
 * Authors : Alberto de Sousa Lopes, Nolan Evard
**/

#include "bikestation.h"

BikeStation::BikeStation(int _capacity) : capacity(_capacity) {
    bikes.reserve(capacity);
}

BikeStation::~BikeStation() {
    ending();
}

void BikeStation::putBikeWithoutMutex(Bike* _bike){
    // TODO: implement this method
    while (bikes.size() == capacity) {
        bikeFull.wait(&mutex);
    }
    bikes.push_back(_bike);
    bikeEmpty.notifyOne();
}

void BikeStation::putBike(Bike* _bike){
    // TODO: implement this method
    mutex.lock();
    putBikeWithoutMutex(_bike);
    mutex.unlock();
}

Bike* BikeStation::getBikeWithoutMutex(size_t _bikeType) {
    // TODO: implement this method
    while (countBikesOfTypeWithoutMutex(_bikeType) == 0) {
        bikeEmpty.wait(&mutex);
    }

    Bike *bike;
    // Search for the position of the bike wanted
    for (size_t i = 0; i < nbBikes; ++i) {
        if (bikes[i]->bikeType == _bikeType) {
            // Person takes a bike
            bike = bikes[i];
            bikes.erase(i);
            break;
        }
    }
    return bike;
}

Bike* BikeStation::getBike(size_t _bikeType) {
    // TODO: implement this method
    mutex.lock();
    Bike *bike = getBikeWithoutMutex(_bikeType);
    mutex.unlock();
    return bike;
}

std::vector<Bike*> BikeStation::addBikes(std::vector<Bike*> _bikesToAdd) {
    // TODO: implement this method
    mutex.lock();
    for (int32_t i = _bikesToAdd.size() - 1; i >= 0 ; ++i) {
        // To avoid the wait inside the function putBike()
        if (nbBikes() == capacity) {
            break;
        }
        // Add the bike
        putBikeWithoutMutex(_bikesToAdd.back());
        _bikesToAdd.pop_back();
    }

    mutex.unlock();
    return _bikesToAdd;
}

std::vector<Bike*> BikeStation::getBikes(size_t _nbBikes) {
    std::vector<Bike*> result;
    size_t idBikeTypes = 0;
    // TODO: implement this method
    mutex.lock();

    while ((idBikeTypes != Bike::nbBikeTypes) && (_nbBikes > 0) && (nbBikes() != 0)) {
        // To avoid the wait inside the function getBike()
        if (countBikesOfTypeWithoutMutex(idBikeTypes) == 0) {
            ++idBikeTypes;
            continue;
        }
        // Get the bike
        result.push_back(getBikeWithoutMutex(idBikeTypes));
        _nbBikes--;
    }
    mutex.unlock();
    return result;
}

size_t BikeStation::countBikesOfTypeWithoutMutex(size_t type) const {
    // TODO: implement this method
    size_t cpt = 0;
    for (size_t i = 0; i < nbBikes(); ++i) {
        if (bikes[i]->bikeType == type) {
            ++cpt;
        }
    }
    return cpt;
}

size_t BikeStation::countBikesOfType(size_t type) const {
    // TODO: implement this method
    size_t cpt = 0;
    mutex.lock();
    cpt = countBikesOfTypeWithoutMutex(type);
    mutex.unlock();
    return cpt;
}

size_t BikeStation::nbBikes() {
    // TODO: implement this method
    return bikes.size();
}

size_t BikeStation::nbSlots() {
    return capacity;
}

void BikeStation::ending() {
   // TODO: implement this method
}
