#include "insurance.h"
#include "costs.h"
#include <pcosynchro/pcothread.h>


Insurance::Insurance(int uniqueId, int fund) : Seller(fund, uniqueId) {}

void Insurance::run() {
    logger() << "Insurance " <<  uniqueId << " starting with fund " << money << std::endl;

    while (true) {
        clock->worker_wait_day_start();
        if (PcoThread::thisThread()->stopRequested()) break;

        // Réception de la somme des cotisations journalières des assurés
        receiveContributions();

        // Payer les factures
        payBills();

        clock->worker_end_day();
    }

    logger() << "Insurance " <<  uniqueId << " stopping with fund " << money << std::endl;
}

void Insurance::receiveContributions() {

    // TODO

    //Increase insurance fund with the daily received contribution
    //This doesn't need to be protected by a mutex (at least not for the moment) 
    //because in this class money related operations are done sequentially.
    this->money += INSURANCE_CONTRIBUTION;

}

void Insurance::invoice(int bill, Seller* who) {

    // TODO
    //If bill is lesser or equal to 0, there's no point in paying the seller.
    if(bill <= 0){
        return;
    }
    //Register new bill to be paid
    //This needs to be mutex protected as multiple threads
    //can invoice the same insurance company at the same time
    mutex.lock();
    this->unpaidBills.emplace_back(who, bill);
    mutex.unlock();

}

void Insurance::payBills() {

    // TODO
    //To avoid starving of some other actors waiting on the insurance payment
    // we must start paying the older bills (the ones at the beginning of the unpaidBills vector)
    auto it = unpaidBills.begin();
    while(it != unpaidBills.end()){
        mutex.lock();
        //If not enough money, stop paying bills
        if(this->money < it->second){
            mutex.unlock();
            break;
        }
        this->money -= it->second;
        mutex.unlock();

        //Pay the seller
        it->first->pay(it->second);

        //Unefficient but forced to use the unpaidBills vector (a list would be more efficient)
        it = unpaidBills.erase(it);
    }
}
