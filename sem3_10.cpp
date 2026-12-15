#include <iostream>
#include <vector>
using namespace std;

struct Point {
    double x, y, z;
};

class Rocket {
private:
    double mass;
    double x, y, z;
    double vx, vy, vz;
public:
    Rocket(double m, double vx0, double vy0, double vz0)
        : mass(m), x(0), y(0), z(0), vx(vx0), vy(vy0), vz(vz0) {}

    void changeVelocity(double dvx, double dvy, double dvz) {
        vx += dvx;
        vy += dvy;
        vz += dvz;
    }

    void updatePosition(double dt) {
        x += vx * dt;
        y += vy * dt;
        z += vz * dt;
    }

    Point getPosition() const {
        return {x, y, z};
    }
};

int main() {
    vector<Rocket> squad;
    squad.reserve(5);
    squad.emplace_back(1000, 10, 0, 50);
    squad.emplace_back(900,  15, -5, 40);
    squad.emplace_back(1100, 12, 8, 45);
    squad.emplace_back(950,  20, 3, 55);
    squad.emplace_back(1050, 8, -10, 60);

    vector<vector<Point>> trajectories(5);
    double dt = 1.0, T = 10.0;

    for (double t = 0.0; t < T; t += dt) {
        for (size_t i = 0; i < squad.size(); ++i) {
            squad[i].updatePosition(dt);
            trajectories[i].push_back(squad[i].getPosition());
        }
    }

    cout << "Конечные положения ракет через " << T << " с:\n";
    for (size_t i = 0; i < squad.size(); ++i) {
        Point p = trajectories[i].back();
        cout << "Ракета " << i + 1 << ": (" << p.x << ", " << p.y << ", " << p.z << ")\n";
    }
    return 0;
}