#include "banker.h"

#include <iostream>
#include <stdexcept>
#include <vector>

using namespace std;

int readNumber()
{
    int value;
    if (!(cin >> value) || value < 0)
        throw runtime_error("Ожидается целое неотрицательное число.");
    return value;
}

vector<int> safeOrder(Resources free, const Matrix& allocated, const Matrix& need)
{
    vector<int> order;
    vector<bool> finished(allocated.size(), false);
    bool progress;

    // Считаем, что завершившийся процесс возвращает все выданные ресурсы.
    do {
        progress = false;

        for (size_t p = 0; p < allocated.size(); ++p) {
            if (finished[p])
                continue;

            size_t r = 0;
            while (r < free.size() && need[p][r] <= free[r])
                ++r;

            if (r != free.size())
                continue;

            for (size_t j = 0; j < free.size(); ++j)
                free[j] += allocated[p][j];

            finished[p] = true;
            order.push_back(static_cast<int>(p + 1));
            progress = true;
        }
    } while (progress && order.size() < allocated.size());

    return order;
}

void showOrder(const vector<int>& order)
{
    cout << "Безопасный порядок:";
    for (int process : order)
        cout << " P" << process;
    cout << '\n';
}

int main()
{
    try {
        cout << "Количество процессов и видов ресурсов: ";
        const int processes = readNumber();
        const int resources = readNumber();

        if (processes == 0 || resources == 0)
            throw runtime_error("Оба числа должны быть больше нуля.");

        Resources free(resources);
        Matrix allocated(processes, Resources(resources));
        Matrix need(processes, Resources(resources));

        cout << "Свободные ресурсы: ";
        for (auto& value : free)
            value = readNumber();

        cout << "Уже выданные ресурсы (строка на процесс):\n";
        for (auto& row : allocated)
            for (auto& value : row)
                value = readNumber();

        cout << "Максимальные потребности (строка на процесс):\n";
        for (int p = 0; p < processes; ++p) {
            for (int r = 0; r < resources; ++r) {
                const int maximum = readNumber();
                if (maximum < allocated[p][r])
                    throw runtime_error("Максимум меньше уже выданного количества.");
                need[p][r] = maximum - allocated[p][r];
            }
        }

        const auto initial = safeOrder(free, allocated, need);
        if (initial.size() != allocated.size()) {
            cout << "Начальное состояние небезопасно.\n";
            return 0;
        }
        showOrder(initial);

        cout << "Номер процесса для запроса (0 — выход): ";
        const int number = readNumber();
        if (number == 0)
            return 0;
        if (number > processes)
            throw runtime_error("Такого процесса нет.");

        const int p = number - 1;
        Resources request(resources);
        cout << "Запрос по каждому виду ресурсов: ";
        for (auto& value : request)
            value = readNumber();

        for (int r = 0; r < resources; ++r) {
            if (request[r] > need[p][r]) {
                cout << "Отказ: запрос превышает потребность процесса.\n";
                return 0;
            }
        }

        for (int r = 0; r < resources; ++r) {
            if (request[r] > free[r]) {
                cout << "Ожидание: свободных ресурсов недостаточно.\n";
                return 0;
            }
        }

        // Пробная выдача. Если безопасного порядка нет, отменим её.
        for (int r = 0; r < resources; ++r) {
            free[r] -= request[r];
            allocated[p][r] += request[r];
            need[p][r] -= request[r];
        }

        const auto order = safeOrder(free, allocated, need);
        if (order.size() != allocated.size()) {
            for (int r = 0; r < resources; ++r) {
                free[r] += request[r];
                allocated[p][r] -= request[r];
                need[p][r] += request[r];
            }

            cout << "Отказ: выдача привела бы к небезопасному состоянию.\n";
            return 0;
        }

        cout << "Запрос одобрен.\n";
        showOrder(order);
    } catch (const exception& error) {
        cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
