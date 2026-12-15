#include <iostream>
#include <vector>
#include <iomanip>
using namespace std;

int main() {
    double v0 = 50.0, g = 9.8, dt = 1.0, t_max = 10.0;
    vector<double> times, velocities;

    for (double t = 0.0; t <= t_max; t += dt) {
        double v = v0 - g * t;
        times.push_back(t);
        velocities.push_back(v);
    }

    cout << fixed << setprecision(2);
    cout << setw(10) << "t (с)" << setw(15) << "v (м/с)" << endl;
    for (size_t i = 0; i < times.size(); ++i) {
        cout << setw(10) << times[i] << setw(15) << velocities[i] << endl;
    }
    cout << "Момент смены знака скорости: t = " << v0 / g << " с\n";
    return 0;
}