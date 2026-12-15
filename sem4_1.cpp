#include <iostream>

class Sensor {
private:
    double signalStrength;
    bool isActive;
public:
    Sensor(double strength) : isActive(true) {
        setSignalStrength(strength);
    }
    void activate() { isActive = true; }
    void deactivate() { isActive = false; }
    void setSignalStrength(double s) {
        signalStrength = (s < 0.0) ? 0.0 : s;
    }
    double getSignalStrength() const { return signalStrength; }
    void printStatus() const {
        std::cout << (isActive ? "Датчик активен" : "Датчик выключен")
                  << " | Сила сигнала: " << signalStrength << " дБ\n";
    }
};

int main() {
    Sensor s1(45.5);
    s1.printStatus();
    s1.setSignalStrength(-10);
    s1.printStatus();
    s1.deactivate();
    s1.printStatus();
    return 0;
}