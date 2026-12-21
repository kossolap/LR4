#ifndef BANKER_H
#define BANKER_H

#include <vector>

using namespace std;

using Resources = vector<long long>;
using Matrix = vector<Resources>;

vector<int> safeOrder(Resources free, const Matrix& allocated, const Matrix& need);

#endif
