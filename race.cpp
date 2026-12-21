#include "race.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <barrier>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <latch>
#include <mutex>
#include <random>
#include <semaphore>
#include <thread>
#include <vector>

using namespace std;

class Monitor {
    mutex guard;

public:
    void publish(Lane& lane, char symbol) {
        lock_guard lock(guard);
        lane.sum += static_cast<unsigned char>(symbol);
        lane.symbol = symbol;
    }
};

RaceResult runRace(size_t count, int steps, Mode mode)
{
    vector<Lane> lanes(count);
    mutex mutexGuard;
    binary_semaphore semaphoreGuard(1);
    barrier rounds(static_cast<ptrdiff_t>(count));
    atomic_flag spin = ATOMIC_FLAG_INIT;
    Monitor monitor;
    atomic<size_t> finish{0};
    latch ready(static_cast<ptrdiff_t>(count));
    latch start(1);
    bool cancelled = false;
    vector<jthread> workers;
    workers.reserve(count);

    try {
        for (size_t id = 0; id < count; ++id) {
            workers.emplace_back([&, id] {
                minstd_rand random(static_cast<unsigned>(id + 1));
                uniform_int_distribution<int> ascii(33, 126);
                Lane& lane = lanes[id];
                lane.id = id + 1;
                auto publish = [&](char symbol) {
                    lane.sum += static_cast<unsigned char>(symbol);
                    lane.symbol = symbol;
                };

                ready.count_down();
                start.wait();
                if (cancelled)
                    return;

                for (int step = 0; step < steps; ++step) {
                    const char symbol = static_cast<char>(ascii(random));
                    switch (mode) {
                    case Mode::Mutex: {
                        lock_guard lock(mutexGuard);
                        publish(symbol);
                        break;
                    }
                    case Mode::Semaphore:
                        semaphoreGuard.acquire();
                        publish(symbol);
                        semaphoreGuard.release();
                        break;
                    case Mode::Barrier:
                        publish(symbol);
                        rounds.arrive_and_wait();
                        break;
                    case Mode::SpinLock:
                        while (spin.test_and_set(memory_order_acquire)) {}
                        publish(symbol);
                        spin.clear(memory_order_release);
                        break;
                    case Mode::SpinWait:
                        while (spin.test_and_set(memory_order_acquire))
                            this_thread::yield();
                        publish(symbol);
                        spin.clear(memory_order_release);
                        break;
                    case Mode::Monitor:
                        monitor.publish(lane, symbol);
                        break;
                    }
                }
                lane.place = finish.fetch_add(1, memory_order_relaxed) + 1;
            });
        }
    } catch (...) {
        cancelled = true;
        start.count_down();
        throw;
    }

    ready.wait();
    // Потоки уже созданы и ждут общего старта.
    const auto begin = chrono::steady_clock::now();
    start.count_down();
    for (auto& worker : workers)
        worker.join();
    const auto end = chrono::steady_clock::now();

    return {chrono::duration<double, milli>(end - begin).count(), lanes};
}

int main()
{
    int count, steps;
    cout << "Число потоков и шагов: ";
    if (!(cin >> count >> steps) || count < 1 || steps < 1) {
        cerr << "Введите два положительных целых числа.\n";
        return 1;
    }

    const array<Mode, 6> modes{Mode::Mutex, Mode::Semaphore, Mode::Barrier,
                               Mode::SpinLock, Mode::SpinWait, Mode::Monitor};
    const array<const char*, 6> names{"Mutex", "Semaphore", "Barrier",
                                       "SpinLock", "SpinWait", "Monitor"};

    try {
        vector<Lane> reference;
        cout << fixed << setprecision(3);
        for (size_t m = 0; m < modes.size(); ++m) {
            array<double, 3> times{};
            RaceResult race{};
            for (size_t trial = 0; trial < times.size(); ++trial) {
                race = runRace(count, steps, modes[m]);
                times[trial] = race.milliseconds;
                if (reference.empty())
                    reference = race.lanes;
                for (size_t id = 0; id < race.lanes.size(); ++id) {
                    if (race.lanes[id].sum != reference[id].sum ||
                        race.lanes[id].symbol != reference[id].symbol) {
                        cerr << "Результаты гонки не совпали.\n";
                        return 1;
                    }
                }
            }
            cout << "\n" << names[m] << " — последняя гонка\n";
            sort(race.lanes.begin(), race.lanes.end(),
                 [](const Lane& a, const Lane& b) { return a.place < b.place; });
            for (const Lane& lane : race.lanes)
                cout << lane.place << ". Поток " << lane.id
                     << " [" << lane.symbol << ']' << '\n';
            sort(times.begin(), times.end());
            cout << "Медиана трёх замеров: " << times[1] << " мс\n";
        }
        cout << "\nКоды символов совпали во всех режимах.\n";
    } catch (const exception& error) {
        cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
