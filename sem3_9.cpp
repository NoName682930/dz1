#include <iostream>
#include <vector>
#include <iomanip>
using namespace std;

int main() {
    vector<double> h = {10.0, 22.5, 29.0, 41.2, 49.5, 58.0, 72.1};
    size_t n = h.size();
    vector<double> smoothed(n);

    if (n > 0) smoothed[0] = h[0];
    if (n > 1) smoothed[n - 1] = h[n - 1];

    for (size_t i = 1; i + 1 < n; ++i) {
        smoothed[i] = (h[i - 1] + h[i] + h[i + 1]) / 3.0;
    }

    cout << fixed << setprecision(2);
    cout << setw(12) << "Исходная" << setw(15) << "Сглаженная" << endl;
    for (size_t i = 0; i < n; ++i) {
        cout << setw(12) << h[i] << setw(15) << smoothed[i] << endl;
    }
    return 0;
}