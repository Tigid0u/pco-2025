/**
 * @file primenumberdetector.h
 * @author Nolan Evard (nolan.evard@heig-vd.ch)
 * @brief Prime number detector single and multi-threaded implementation
 * @version 0.1
 * @date 2025-10-02
 * 
 * @copyright Copyright (c) 2025
 * 
 */
#ifndef PRIMENUMBERDETECTOR_H
#define PRIMENUMBERDETECTOR_H

#include "logging.h"

#include <cstdint>
#include <cstddef>
#include <cmath>
#include <pcosynchro/pcothread.h>

class PrimeNumberDetectorInterface
{
public:
    virtual bool isPrime(uint64_t number) = 0;
};

class PrimeNumberDetector : public PrimeNumberDetectorInterface
{
public:
    bool isPrime(uint64_t /*number*/) override;
};

class PrimeNumberDetectorMultiThread : public PrimeNumberDetectorInterface
{
private:
    size_t nb_threads;
    bool isNumberPrime;
public:
    PrimeNumberDetectorMultiThread(size_t /*nbThreads*/);

    bool isPrime(uint64_t /*number*/) override;
    void isPrimeTask(uint64_t/*number*/, uint64_t /*begin*/, uint64_t /*end*/);

};

#endif // PRIMENUMBERDETECTOR_H
