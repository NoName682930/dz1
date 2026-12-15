#include <iostream>
#include <vector>
#include <algorithm>
#include <iomanip>
using namespace std;

int main() {
    vector<double> times1 = {0, 1, 2, 3, 4, 5, 6};
    vector<double> heights1 = {0, 25, 40, 45, 40, 25, 0};

    vector<double> times2 = {0, 1, 2, 3, 4, 5, 6, 7};
    vector<double> heights2 = {0, 30, 50, 60, 60, 50, 30, 0};

    auto maxIt1 = max_element(heights1.begin(), heights1.end());
    double tMax1 = times1[distance(heights1.begin(), maxIt1)];
    auto fallIt1 = find_if(heights1.begin() + 1, heights1.end(), [](double h){ return h <= 0.0; });
    double tFall1 = (fallIt1 != heights1.end()) ? times1[distance(heights1.begin(), fallIt1)] : times1.back();

    auto maxIt2 = max_element(heights2.begin(), heights2.end());
    double tMax2 = times2[distance(heights2.begin(), maxIt2)];
    auto fallIt2 = find_if(heights2.begin() + 1, heights2.end(), [](double h){ return h <= 0.0; });
    double tFall2 = (fallIt2 != heights2.end()) ? times2[distance(heights2.begin(), fallIt2)] : times2.back();

    cout << setw(10) << "Ракета" << setw(15) << "max_height"
         << setw(15) << "time_of_max" << setw(15) << "time_of_fall" << endl;
    cout << setw(10) << "Ракета 1" << setw(15) << *maxIt1 << setw(15) << tMax1 << setw(15) << tFall1 << endl;
    cout << setw(10) << "Ракета 2" << setw(15) << *maxIt2 << setw(15) << tMax2 << setw(15) << tFall2 << endl;

    cout << (*maxIt1 > *maxIt2 ? "Ракета 1 поднялась выше.\n" : "Ракета 2 поднялась выше.\n");
    cout << (tFall1 > tFall2 ? "Ракета 1 дольше была в воздухе.\n" : "Ракета 2 дольше была в воздухе.\n");
    return 0;
}