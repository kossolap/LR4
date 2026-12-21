#ifndef RACE_H
#define RACE_H

#include <cstddef>
#include <cstdint>
#include <vector>

using namespace std;

enum class Mode { Mutex, Semaphore, Barrier, SpinLock, SpinWait, Monitor };

struct Lane {
    uint64_t sum = 0;
    char symbol = ' ';
    size_t place = 0;
    size_t id = 0;
};

struct RaceResult {
    double milliseconds;
    vector<Lane> lanes;
};

RaceResult runRace(size_t count, int steps, Mode mode);

#endif
