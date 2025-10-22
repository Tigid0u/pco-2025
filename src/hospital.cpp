// hospital.cpp
#include "hospital.h"
#include "costs.h"
#include <pcosynchro/pcothread.h>

Hospital::Hospital(int id, int fund, int maxBeds)
: Seller(fund, id), maxBeds(maxBeds), nbNursingStaff(maxBeds) {
    stocks[ItemType::SickPatient] = 0;
    stocks[ItemType::RehabPatient] = 0;
}

void Hospital::run() {
    logger() << "Hospital " <<  uniqueId << " starting with fund " << money << ", maxBeds " << maxBeds << std::endl;

    while (true) {
        clock->worker_wait_day_start();
        if (PcoThread::thisThread()->stopRequested()) break;

        transferSickPatientsToClinic();
        updateRehab();
        payNursingStaff();

        clock->worker_end_day();
    }

    logger() << "Hospital " <<  uniqueId << " stopping with fund " << money << std::endl;
}

void Hospital::transferSickPatientsToClinic() {

    // TODO

    mutex.lock();
    if (stocks[ItemType::SickPatient] == 0) {
        mutex.unlock();
        logger() << "Hospital [" << std::to_string(this->getUniqueId()) << "] does not have any sick patient." << std::endl;
        return;
    }

    // Select random clinic to transfer all of the sick patients
    chooseRandomSeller(this->clinics)->transfer(ItemType::SickPatient, stocks[ItemType::SickPatient]);
    // Send bill to insurance
    this->insurance->invoice(getCostPerService(ServiceType::PreTreatmentStay)
                                 * stocks[ItemType::SickPatient], this);
    // No more sick patients inside the hospital
    stocks[ItemType::SickPatient] = 0;
    mutex.unlock();
}

void Hospital::updateRehab() {

    // TODO
    int nbPatientDoneRehab = 0;

    mutex.lock();
    // Decrement le days the patient has to stay in the hospital and free the rehabilitated patients
    for (auto it = this->rehabPatients.begin(); it != this->rehabPatients.end();) {
        if (it->daysRemaining > 0)
            (it->daysRemaining)--;

        if (it->daysRemaining == 0) {
            // return the next it otherwise, we would have iterator issues
            it = this->rehabPatients.erase(it);

            this->nbFreed++;
            nbPatientDoneRehab++;
            stocks[ItemType::RehabPatient]--;
        } else {
            std::next(it);
        }
    }

    // Send bill to insurance
    if (nbPatientDoneRehab) {
        this->insurance->invoice(getCostPerService(ServiceType::Rehab)
                                 * nbPatientDoneRehab, this);
    }

    mutex.unlock();
}

void Hospital::payNursingStaff() {
    // TODO

    mutex.lock();
    // Update the amount of money hold by the hospital and the number of employees paid.
    this->money -= (getEmployeeSalary(EmployeeType::NursingStaff) * this->nbNursingStaff);
    this->nbEmployeesPaid += this->nbNursingStaff;
    mutex.unlock();
}

void Hospital::pay(int bill) {
    // TODO

    mutexPay.lock();
    this->money += bill;
    mutexPay.unlock();
}

int Hospital::transfer(ItemType what, int qty) {
    // TODO

    if (qty < 1) throw std::invalid_argument("Error: cannot transfer less than 1 patient to Hospital [" + std::to_string(this->getUniqueId()) + "].\n");

    int nbPatientTaken = 0;

    mutex.lock();
    if (this->getFund() <= 0) {
        mutex.unlock();
        logger() << "Hospital [" << std::to_string(this->getUniqueId()) << "] does not have the necessery funds to accept any more patients." << std::endl;
        return nbPatientTaken;
    }

    while(nbPatientTaken < qty) {
        // Check if there is enough beds for new patients
        if ((this->getNumberPatients() - nbFreed) >= this->maxBeds) {
            mutex.unlock();
            logger() << "Hospital [" << std::to_string(this->getUniqueId()) << "] does not have enough beds for any new patients." << std::endl;
            break;
        }

        // Take in a new patient
        switch(what) {
        case ItemType::RehabPatient :
            stocks[ItemType::RehabPatient]++;
            this->rehabPatients.push_back({REHAB_TIME});
            break;
        case ItemType::SickPatient :
            stocks[ItemType::SickPatient]++;
            break;
        default:
            throw  std::invalid_argument("Error: only rehab or sick patient can be transferred.\n");
        }
        ++nbPatientTaken;
    }
    std::cout << nbPatientTaken << std::endl;
    mutex.unlock();

    return nbPatientTaken;
}

int Hospital::getNumberPatients() {
    return stocks[ItemType::SickPatient] + stocks[ItemType::RehabPatient] + nbFreed;
}

void Hospital::setClinics(std::vector<Seller*> c) {
    clinics = std::move(c);
}

void Hospital::setInsurance(Seller* ins) { 
    insurance = ins; 
}
