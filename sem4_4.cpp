#include <iostream>

class Gyroscope {
private:
    double angularVelocity;
    bool calibrationRequired;
public:
    Gyroscope(double vel, bool req) : angularVelocity(vel), calibrationRequired(req) {}
    void calibrate() { calibrationRequired = false; }
    void printStatus() const {
        std::cout << "Скорость: " << angularVelocity << "°/с | "
                  << (calibrationRequired ? "Калибровка требуется" : "Калибровка не требуется")
                  << "\n";
    }
};

int main() {
    Gyroscope g1(120.5, true);
    g1.printStatus();
    g1.calibrate();
    g1.printStatus();
    return 0;
}