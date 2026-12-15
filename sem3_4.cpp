#include <iostream>
#include <vector>
#include <numeric>
#include <iomanip>
using namespace std;

int main() {
    double v0 = 50.0, g = 9.8, dt = 1.0, t_max = 10.0;
    vector<double> velocities;

    for (double t = 0.0; t <= t_max; t += dt) {
        velocities.push_back(v0 - g * t);
    }

    if (velocities.empty()) {
        cout << "Вектор скоростей пуст.\n";
        return 0;
    }

    double sum = accumulate(velocities.begin(), velocities.end(), 0.0);
    double avg = sum / velocities.size();

    cout << fixed << setprecision(2);
    cout << "Средняя скорость за полет: " << avg << " м/с\n";
    return 0;
}