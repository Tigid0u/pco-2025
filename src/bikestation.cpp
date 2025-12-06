/**
 * Authors : Alberto de Sousa Lopes, Nolan Evard
**/

#include "bikestation.h"

BikeStation::BikeStation(int _capacity) : capacity(_capacity) {
    bikes.reserve(capacity);
    shouldEnd = false;

    nextPutTicket = 0;
    ticketBeingServedPut = 0;

    nextGetTicket = 0;
    ticketBeingServedGet = 0;
}

BikeStation::~BikeStation() {
    ending();
}

void BikeStation::putBikeWithoutMutex(Bike* _bike){
    // TODO: implement this method

    uint64_t myTicket = nextPutTicket++;
    // Check that it's this thread's turn to add a bike or if the station is full
    while ((bikes.size() == capacity) || (myTicket != ticketBeingServedPut)) {
        bikeFull.wait(&mutex);
        if (shouldEnd) {
            return;
        }
    }
    // Add the bike
    bikes.push_back(_bike);
    // FIFO
    ++ticketBeingServedPut;
    bikeEmpty.notifyAll();
}

void BikeStation::putBike(Bike* _bike){
    // TODO: implement this method
    mutex.lock();
    putBikeWithoutMutex(_bike);
    mutex.unlock();
}

Bike* BikeStation::popBikeType(size_t _bikeType) {
    Bike *bike;
    // Search for the position of the bike wanted
    for (size_t i = 0; i < bikes.size(); ++i) {
        if (bikes[i]->bikeType == _bikeType) {
            // Person takes a bike
            bike = bikes[i];
            bikes.erase(bikes.begin() + i);
            break;
        }
    }
    return bike;
}

Bike* BikeStation::getBikeWithoutMutex(size_t _bikeType) {
    // TODO: implement this method

    uint64_t myTicket = nextGetTicket++;
    while ((countBikesOfTypeWithoutMutex(_bikeType) == 0) ||
           (myTicket != ticketBeingServedGet)) {
        bikeEmpty.wait(&mutex);
        if (shouldEnd) {
            return nullptr;
        }
    }

    Bike *bike = popBikeType(_bikeType);

    // FIFO
    ++ticketBeingServedGet;
    bikeFull.notifyAll();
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
    size_t size = _bikesToAdd.size();
    for (int32_t i = 0; i < size ; ++i) {
        // End of simulation
        if (shouldEnd) {
            return _bikesToAdd;
        }
        // To avoid the wait inside the function putBike()
        if (bikes.size() == capacity) {
            break;
        }
        // Add the bike
        bikes.push_back(_bikesToAdd.back());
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

    while ((_nbBikes > 0) && (bikes.size() > 0)) {
        // End of simulation
        if (shouldEnd) {
            return result;
        }
        // To avoid the wait inside the function getBike()
        if (countBikesOfTypeWithoutMutex(idBikeTypes) == 0) {
            ++idBikeTypes;
            continue;
        }
        // Get the bike
        result.push_back(popBikeType(idBikeTypes));
        _nbBikes--;
    }
    mutex.unlock();
    return result;
}

size_t BikeStation::countBikesOfTypeWithoutMutex(size_t type) const {
    // TODO: implement this method
    size_t cpt = 0;
    for (size_t i = 0; i < bikes.size(); ++i) {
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
    mutex.lock();
    size_t size = bikes.size();
    mutex.unlock();
    return size;
}

size_t BikeStation::nbSlots() {
    return capacity;
}

void BikeStation::ending() {
   // TODO: implement this method
    mutex.lock();
    shouldEnd = true;
    bikeEmpty.notifyAll();
    bikeFull.notifyAll();
    mutex.unlock();
}
