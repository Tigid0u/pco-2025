// ambulance.cpp
#include "ambulance.h"
#include "costs.h"
#include <pcosynchro/pcothread.h>


Ambulance::Ambulance(int id, int fund,
                     std::vector<ItemType> resourcesSupplied,
                     std::map<ItemType,int> initialStocks)
: Seller(fund, id), resourcesSupplied(resourcesSupplied) {
    for (auto it : resourcesSupplied) {
        stocks[it] = initialStocks.count(it) ? initialStocks[it] : 0;
    }
}

void Ambulance::run() {
    logger() << "Ambulance " <<  uniqueId << " starting with fund " << money << std::endl;

    while (true) {
        clock->worker_wait_day_start();
        if (PcoThread::thisThread()->stopRequested()) break;

        sendPatients();

        clock->worker_end_day();
    }

    logger() << "Ambulance " <<  uniqueId << " stopping with fund " << money << std::endl;
}

void Ambulance::sendPatients() {
    // Choisir un hôpital au hasard
    auto* hospital = chooseRandomSeller(hospitals);
    // Déterminer le nombre de patients à envoyer
    int nbPatientsToTransfer = 1 + rand() % 5;

    // TODO
    int employeeSalary = getEmployeeSalary(EmployeeType::EmergencyStaff);

    mutex.lock();

    if (stocks[ItemType::SickPatient] <= 0 || !(this->money - employeeSalary >= 0)) {
        // nothing to do
        mutex.unlock();
        return;
    }
    mutex.unlock();

    int nbCanBeTransfered = std::min(nbPatientsToTransfer, stocks[ItemType::SickPatient]);

    
    int actually_transferred = hospital->transfer(ItemType::SickPatient, nbCanBeTransfered);
    
    
    //If no patient could be transfered (hospital is full) the employee doesn't get paid
    if(actually_transferred > 0){
        //Pay employee and decrease SickPatients stock by the number of actually transfered patients
        mutex.lock();
        this->money -= employeeSalary;
        stocks[ItemType::SickPatient] -= actually_transferred;
        nbEmployeesPaid++;

        //Release mutex before calling another actor (as we cannot detain more than one mutex at a time)
        mutex.unlock();

        // Invoice insurance for the actual number transported
        insurance->invoice(getCostPerService(ServiceType::Transport) * actually_transferred, this);
    }
}

void Ambulance::pay(int bill) {
    // TODO
    mutex.lock();
    this->money += bill;
    mutex.unlock();
}

void Ambulance::setHospitals(std::vector<Seller*> h) {
    hospitals = std::move(h);
}

void Ambulance::setInsurance(Seller* ins) { 
    insurance = ins; 
}

int Ambulance::getNumberPatients() {
    return stocks[ItemType::SickPatient];
}
