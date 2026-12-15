#include <iostream>
#include <vector>
#include <iomanip>
using namespace std;

int main() {
    double v0 = 50.0, g = 9.8, dt = 1.0;
    if (v0 <= 0) {
        cout << "Предупреждение: начальная скорость должна быть > 0\n";
        return 1;
    }

    vector<double> times, heights;
    int estSize = (int)(v0 * 2.0 / g / dt) + 2;
    times.reserve(estSize);
    heights.reserve(estSize);

    for (double t = 0.0; t <= 1000.0; t += dt) {
        double h = v0 * t - 0.5 * g * t * t;
        if (h < 0.0) break;
        times.push_back(t);
        heights.push_back(h);
    }

    cout << fixed << setprecision(2);
    cout << setw(10) << "Время (с)" << setw(15) << "Высота (м)" << endl;
    for (size_t i = 0; i < times.size(); ++i) {
        cout << setw(10) << times[i] << setw(15) << heights[i] << endl;
    }
    return 0;
}