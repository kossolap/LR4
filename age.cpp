#include "age.h"

#include <array>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <tuple>
#include <vector>

using namespace std;

bool validDate(Date date)
{
    if (date.year < 1 || date.year > 9999 ||
        date.month < 1 || date.month > 12)
        return false;

    const array<int, 12> days{31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = date.year % 4 == 0 &&
                      (date.year % 100 != 0 || date.year % 400 == 0);
    const int limit = days[date.month - 1] + (date.month == 2 && leap);
    return date.day >= 1 && date.day <= limit;
}

int ageAt(Date birth, Date asOf)
{
    int age = asOf.year - birth.year;
    if (tie(asOf.month, asOf.day) < tie(birth.month, birth.day))
        --age;
    return age;
}

Totals countAges(const vector<Employee>& employees, size_t first,
                 size_t last, Date asOf)
{
    Totals result{};
    for (size_t i = first; i < last; ++i) {
        const Employee& employee = employees[i];
        GradeTotal& total = result[employee.grade];
        total.years += ageAt(employee.birth, asOf);
        ++total.count;
    }
    return result;
}

Totals countParallel(const vector<Employee>& employees, size_t workers, Date asOf)
{
    vector<Totals> partial(workers);
    vector<thread> threads;
    threads.reserve(workers);

    // Каждому потоку выделяем свою часть массива.
    const size_t base = employees.size() / workers;
    const size_t extra = employees.size() % workers;
    size_t first = 0;

    try {
        for (size_t i = 0; i < workers; ++i) {
            const size_t last = first + base + (i < extra);
            threads.emplace_back([&, i, first, last] {
                partial[i] = countAges(employees, first, last, asOf);
            });
            first = last;
        }
    } catch (...) {
        for (thread& worker : threads)
            worker.join();
        throw;
    }

    for (thread& worker : threads)
        worker.join();

    // После join можно сложить результаты всех потоков.
    Totals result{};
    for (const Totals& part : partial) {
        for (size_t grade = 0; grade < result.size(); ++grade) {
            result[grade].years += part[grade].years;
            result[grade].count += part[grade].count;
        }
    }
    return result;
}

int main()
{
    try {
        long long count, workerCount;
        Date asOf{};

        cout << "Количество сотрудников и потоков: ";
        if (!(cin >> count >> workerCount) || count < 0 || workerCount < 1)
            throw runtime_error("Укажите число сотрудников от 0 и число потоков от 1.");

        cout << "Дата расчёта (день месяц год): ";
        if (!(cin >> asOf.day >> asOf.month >> asOf.year) || !validDate(asOf))
            throw runtime_error("Некорректная дата расчёта.");

        vector<Employee> employees;
        employees.reserve(static_cast<size_t>(count));

        for (long long i = 0; i < count; ++i) {
            Employee employee{};
            int grade;

            cout << "\nСотрудник " << i + 1 << ". ФИО: ";
            if (!getline(cin >> ws, employee.name))
                throw runtime_error("Не указано ФИО.");

            cout << "Пол (например, Ж или М): ";
            if (!getline(cin, employee.sex) ||
                employee.sex.find_first_not_of(" \t\r") == string::npos)
                throw runtime_error("Не указан пол.");

            cout << "Дата рождения и грейд (день месяц год, 1 — junior, "
                    "2 — middle, 3 — senior): ";
            Date& birth = employee.birth;

            if (!(cin >> birth.day >> birth.month >> birth.year >> grade) ||
                !validDate(birth) || grade < 1 || grade > 3 ||
                tie(birth.year, birth.month, birth.day) >
                tie(asOf.year, asOf.month, asOf.day))
                throw runtime_error("Некорректная дата рождения или грейд.");

            employee.grade = static_cast<size_t>(grade - 1);
            employees.push_back(employee);
        }

        using Clock = chrono::steady_clock;
        const auto start = Clock::now();
        const Totals sequential = countAges(employees, 0, employees.size(), asOf);
        const auto middle = Clock::now();
        const Totals parallel =
            countParallel(employees, static_cast<size_t>(workerCount), asOf);
        const auto finish = Clock::now();

        const array<const char*, 3> names{"junior", "middle", "senior"};
        for (size_t i = 0; i < names.size(); ++i) {
            if (sequential[i].years != parallel[i].years ||
                sequential[i].count != parallel[i].count)
                throw logic_error("Результаты расчётов не совпали.");
        }

        cout << fixed << setprecision(2) << "\nСредний возраст по грейдам:\n";
        for (size_t i = 0; i < names.size(); ++i) {
            cout << names[i] << ": ";
            if (parallel[i].count == 0)
                cout << "нет сотрудников\n";
            else
                cout << static_cast<double>(parallel[i].years) / parallel[i].count
                     << " лет (сотрудников: " << parallel[i].count << ")\n";
        }

        using Microseconds = chrono::duration<double, micro>;
        cout << "Результаты двух расчётов совпали.\n"
             << "Без многопоточности: "
             << Microseconds(middle - start).count() << " мкс\n"
             << "С многопоточностью (" << workerCount << "): "
             << Microseconds(finish - middle).count() << " мкс\n";
    } catch (const exception& error) {
        cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
