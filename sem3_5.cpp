#include <iostream>
#include <vector>
#include <iomanip>
using namespace std;

int main() {
    double vx = 30.0, vy = 20.0, vz = 40.0;
    double dt = 1.0, t_max = 5.0;
    double x = 0.0, y = 0.0, z = 0.0;

    vector<vector<double>> traj;
    traj.reserve((size_t)(t_max / dt) + 1);

    cout << fixed << setprecision(2);
    cout << setw(8) << "t" << setw(10) << "x" << setw(10) << "y" << setw(10) << "z" << endl;

    for (double t = 0.0; t <= t_max; t += dt) {
        traj.push_back({x, y, z});
        cout << setw(8) << t << setw(10) << x << setw(10) << y << setw(10) << z << endl;
        x += vx * dt;
        y += vy * dt;
        z += vz * dt;
    }
    return 0;
}