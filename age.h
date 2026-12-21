#ifndef AGE_H
#define AGE_H

#include <array>
#include <cstddef>
#include <string>
#include <vector>

using namespace std;

struct Date {
    int day, month, year;
};

struct Employee {
    string name;
    string sex;
    Date birth;
    size_t grade;
};

struct GradeTotal {
    long long years = 0;
    size_t count = 0;
};

using Totals = array<GradeTotal, 3>;

bool validDate(Date date);
int ageAt(Date birth, Date asOf);
Totals countAges(const vector<Employee>& employees, size_t first,
                 size_t last, Date asOf);
Totals countParallel(const vector<Employee>& employees, size_t workers, Date asOf);

#endif
