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

    mutex.lock();

    int available = stocks[ItemType::SickPatient];
    int employeeSalary = getEmployeeSalary(EmployeeType::EmergencyStaff);
    int remainingFunds = this->getFund() - this->getAmountPaidToEmployees(EmployeeType::EmergencyStaff);
    bool canBePaid = remainingFunds - employeeSalary >= 0;

    if (available <= 0 || !canBePaid) {
        // nothing to do
        mutex.unlock();
        return;
    }

    int reserve = std::min(nbPatientsToTransfer, available);

    // "Reserve" the patients and the salary (so other threads cannot use them)
    stocks[ItemType::SickPatient] -= reserve;
    this->money -= employeeSalary;
    nbEmployeesPaid++;

    //Release mutex before calling another actor (as we cannot detain more than one mutex at a time)
    mutex.unlock();

    int actually_transferred = hospital->transfer(ItemType::SickPatient, reserve);

    // Invoice insurance for the actual number transported
    insurance->invoice(getCostPerService(ServiceType::Transport) * actually_transferred, this);

    // If fewer patients were actually transferred, return leftovers to the stock.
    if (actually_transferred < reserve) {
        int leftover = reserve - actually_transferred;
        mutex.lock();
        stocks[ItemType::SickPatient] += leftover;

        //If no patient could be transfered (hospital is full) the employee doesn't get paid
        if(actually_transferred == 0){
            this->money += employeeSalary;
        }
        mutex.unlock();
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
