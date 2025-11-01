#include "clinic.h"
#include "costs.h"
#include <pcosynchro/pcothread.h>
#include <iostream>
#include <random>

Clinic::Clinic(int id, int fund, std::vector<ItemType> resourcesNeeded)
: Seller(fund, id), resourcesNeeded(std::move(resourcesNeeded)) {
    for (auto it : this->resourcesNeeded) {
        stocks[it] = 0;
    }

    stocks[ItemType::SickPatient] = 0;
    stocks[ItemType::RehabPatient] = 0;
}

void Clinic::run() {
    logger() << "Clinic " <<  uniqueId << " starting with fund " << money << std::endl;

    while (true) {
        clock->worker_wait_day_start();
        if (PcoThread::thisThread()->stopRequested()) break;

        // Essayer de traiter le prochain patient
        processNextPatient();

        // Transférer les patients déjà traités vers un hôpital pour leur réhabilitation
        sendPatientsToRehab();

        // Payer les factures en retard
        payBills();

        clock->worker_end_day();
    }

    logger() << "Clinic " <<  uniqueId << " stopping with fund " << money << std::endl;
}


int Clinic::transfer(ItemType what, int qty) {

    // TODO
    if (what != ItemType::SickPatient)
        throw std::invalid_argument("Error: only sick patients can be transferred\n");

    if (qty < 1)
        throw std::invalid_argument("Error: cannot transfer less than 1 patient to a clinic\n");

    mutex.lock();
    if (this->getFund() <= 0) {
        mutex.unlock();
        logger() << "Clinic does not have the necessary funds to welcome any new patient." << std::endl;
        return 0;
    }

    if (this->haveUnpaidBills()) {
        mutex.unlock();
        logger() << "Clinic cannot accept patients because of unpaid bills." << std::endl;
        return 0;
    }

    stocks[what] += qty;
    mutex.unlock();

    this->queueSick += qty;

    return qty;
}

bool Clinic::hasResourcesForTreatment() const {

    // TODO
    for (const auto& it : this->resourcesNeeded) {
        if (stocks.at(it) == 0) return false;
    }
    return true;
}

void Clinic::payBills() {

    // TODO
    /*for (int i = this->unpaidBills.size() - 1; i >= 0; --i) {
        while(1) {
            // Removes the bill once it has been fully paid
            if (this->unpaidBills[i].second == 0) {
                this->unpaidBills.pop_back();
                break;
            }
            // Can't pay the bills if not enough funds
            if (this->getFund() < getCostPerUnit(it)) return;

            this->money -= getCostPerUnit(it);
            this->unpaidBills[i].second--;
        }
    }*/

    // Version 2 look in orderResources() for the Version 2 aswell
    mutex.lock();
    for (int i = this->unpaidBills.size() - 1; i >= 0; --i) {
        if (this->getFund() < this->unpaidBills[i].second) continue;

        this->money -= this->unpaidBills[i].second;
        // Paying the supplier
        this->unpaidBills[i].first->pay(this->unpaidBills[i].second);
        // Removes the bill once it has been fully paid
        this->unpaidBills[i].swap(this->unpaidBills[unpaidBills.size() - 1]);
        this->unpaidBills.pop_back();
    }
    mutex.unlock();
}

void Clinic::processNextPatient() {

    // TODO
    mutex.lock();
    if (this->getFund() < getEmployeeSalary(EmployeeType::TreatmentSpecialist)) {
        mutex.unlock();
        logger() << "Not enough funds to pay the doctor" << std::endl;
        return;
    }
    mutex.unlock();

    // Checks if need resources for treatment
    if (!hasResourcesForTreatment()) {
        logger() << "Not enough resources for treatment. Trying to purchase some..." << std::endl;
        if (this->haveUnpaidBills()) {
            logger() << "The clinic has unpaid bills, so it cannot purchase resources for the treatment."
                    << " No patient can be treated." << std::endl;
            return;
        }
        this->orderResources();
    }

    this->treatOne();
}

bool Clinic::haveUnpaidBills() const {
    if (this->unpaidBills.empty()) return false;
    return true;
}

void Clinic::sendPatientsToRehab() {

    // TODO
    if (stocks[ItemType::RehabPatient] == 0) {
        logger() << "Clinic does not have any rehab patient to send to a hospital." <<std::endl;
        return;
    }

    // Sends all the rehab patient if possible to hospitals
    int nbPatientTaken = 0;
    for (int i = 0; nbPatientTaken != stocks[ItemType::RehabPatient] && i < this->hospitals.size(); ++i) {
        nbPatientTaken += this->hospitals[i]->transfer(ItemType::RehabPatient,
                                                       stocks[ItemType::RehabPatient] - nbPatientTaken);
    }

    stocks[ItemType::RehabPatient] -= nbPatientTaken;
    // Send invoice to insurance
    if (nbPatientTaken)
        this->insurance->invoice(getCostPerService(ServiceType::Treatment) * nbPatientTaken, this);
}

void Clinic::orderResources() {

    // TODO
    /*
    for (auto it : this->resourcesNeeded) {
        if (stocks[it] == 0) {
            // Adds in "unpaidBills" vector the resources needed for every sick patients
            this->chooseRandomSupplier(it)->buy(it, this->queueSick);
            this->unpaidBills.emplace_back(it, this->queueSick);
            stocks[it] += this->queueSick;
        }
    }*/

    // Version 2 look in payBills() for the Version 2 aswell
    for (auto& it : this->resourcesNeeded) {
        if (stocks[it] == 0) {
            // Adds in "unpaidBills" vector the resources needed for every sick patients
            auto supplier = this->chooseRandomSupplier(it);
            int cost = supplier->buy(it, 1);
            if (cost != 0) {
                this->unpaidBills.emplace_back(supplier, cost);
                stocks[it] += 1;
            }
        }
    }
}

void Clinic::treatOne() {

    // TODO
    mutex.lock();
    this->stocks[ItemType::SickPatient] = --(this->queueSick);
    this->money -= getEmployeeSalary(EmployeeType::TreatmentSpecialist);
    mutex.unlock();

    this->stocks[ItemType::RehabPatient]++;

    // Updates stocks of resources like a Seringue for example
    for (auto& it : this->resourcesNeeded) {
        stocks[it]--;
    }
    this->nbEmployeesPaid++;
}

void Clinic::pay(int bill) {

    // TODO
    if (bill < 0)
        throw std::invalid_argument("Error: cannot receive a negative bill\n");
    mutex.lock();
    this->money += bill;
    mutex.unlock();
}

Supplier *Clinic::chooseRandomSupplier(ItemType item) {
    std::vector<Supplier*> availableSuppliers;

    // Sélectionner les Suppliers qui ont la ressource recherchée
    for (Seller* seller : suppliers) {
        auto* sup = dynamic_cast<Supplier*>(seller);
        if (sup->sellsResource(item)) {
            availableSuppliers.push_back(sup);
        }
    }

    // Choisir aléatoirement un Supplier dans la liste
    assert(availableSuppliers.size());
    std::vector<Supplier*> out;
    std::sample(availableSuppliers.begin(), availableSuppliers.end(), std::back_inserter(out),
            1, std::mt19937{std::random_device{}()});
    return out.front();
}

void Clinic::setHospitalsAndSuppliers(std::vector<Seller*> hospitals, std::vector<Seller*> suppliers) {
    this->hospitals = hospitals;
    this->suppliers = suppliers;
}

void Clinic::setInsurance(Seller* ins) { 
    insurance = ins; 
}


int Clinic::getTreatmentCost() {
    return 0;
}

int Clinic::getWaitingPatients() {
    return stocks[ItemType::SickPatient];
}

int Clinic::getNumberPatients() {
    return stocks[ItemType::SickPatient] + stocks[ItemType::RehabPatient];
}

Pulmonology::Pulmonology(int uniqueId, int fund) :
    Clinic::Clinic(uniqueId, fund, {ItemType::Pill, ItemType::Thermometer}) {}

Cardiology::Cardiology(int uniqueId, int fund) :
    Clinic::Clinic(uniqueId, fund, {ItemType::Syringe, ItemType::Stethoscope}) {}

Neurology::Neurology(int uniqueId, int fund) :
    Clinic::Clinic(uniqueId, fund, {ItemType::Pill, ItemType::Scalpel}) {}
