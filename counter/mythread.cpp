#include <mutex>
#include "mythread.h"

static volatile long unsigned int counter;

// Found the mutex idea in the pcologger.h file but used copilot to generate usage examples.
static std::mutex counterMutex;

void runTask(unsigned long nbIterations)
{
    long unsigned int i = 0;

    while (i < nbIterations)
    {
        //Mutex lock the counter ressource until it is unlocked so no other thread can edit it at the same time.
        counterMutex.lock();
        counter++;
        counterMutex.unlock();
        i++;
    }
}

void initCounter()
{
    counter = 0;
}

long unsigned int getCounter()
{
    return counter;
}
