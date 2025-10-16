/**
 * @file primenumberdetector.cpp
 * @author Nolan Evard (nolan.evard@heig-vd.ch)
 * @brief Prime number detector single and multi-threaded implementation
 * @version 0.1
 * @date 2025-10-02
 * 
 * @copyright Copyright (c) 2025
 * 
 */

#include "primenumberdetector.h"
#include <vector>

/**
 * @brief Check if a number is prime
 * 
 * @param number : number to check
 * @return true if the number is prime
 * @return false if the number is not prime
 */
bool PrimeNumberDetector::isPrime(uint64_t number) {
    uint64_t sqrtOfNumber = std::sqrt(number);

    for(uint64_t i = 2; i <= sqrtOfNumber; i++){
        if(number % i == 0)
            return false;
    }
    return true;
}

/**
 * @brief Construct a new Prime Number Detector Multi Thread object
 * 
 * @param nbThreads : number of threads to use for the calculation
 */
PrimeNumberDetectorMultiThread::PrimeNumberDetectorMultiThread(size_t nbThreads) {
    this->nb_threads = nbThreads;
    this->isNumberPrime = false;
}

/**
 * @brief Check if a number is prime using multiple threads
 * 
 * @param number : number to check
 * @return true if the number is prime
 * @return false if the number is not prime
 */
bool PrimeNumberDetectorMultiThread::isPrime(uint64_t number) {
    this->isNumberPrime = false;
    uint64_t sqrtOfNumber = std::sqrt(number);
    uint64_t step = sqrtOfNumber/this->nb_threads, start, stop;
    std::vector<PcoThread*> threads;
    
    
    for(int i = 0; i < this->nb_threads; i++){
        //The check starts at 2 for the first thread
        start = (i==0 ? 2 : i * step);
        stop = (i+1) * step - 1;
        threads.push_back(new PcoThread(&PrimeNumberDetectorMultiThread::isPrimeTask, this, number, start, stop));
    }

    //Wait for all the threads to join
    for(int i = 0; i < this->nb_threads; i++){
        threads[i]->join();
    }

    //Result is true if no thread found a divisor
    return !this->isNumberPrime;
}

/**
 * @brief Task executed by each thread to check if a number is prime in a given range
 * 
 * @param number : number to check
 * @param begin : start of the range
 * @param end : end of the range
 */
void PrimeNumberDetectorMultiThread::isPrimeTask(uint64_t number, uint64_t begin, uint64_t end){
    for(; begin <= end; begin++){
        //If a prime number has been found, terminate thread execution
        if(this->isNumberPrime)
            return;
        if(begin != 0 && number % begin == 0){
            this->isNumberPrime = true;
            return;
        }
    }
}
