#include <iostream>
#include <vector>
#include <algorithm>
using namespace std;

int main() {
    vector<double> times = {0.0, 1.0, 2.0, 3.0, 4.0, 5.0};
    vector<double> heights = {10.0, 25.1, 30.4, 25.9, 11.6, -12.5};

    auto it = find_if(heights.begin(), heights.end(), [](double h) {
        return h <= 0.0;
    });

    if (it == heights.end()) {
        cout << "Падения в заданном диапазоне не было.\n";
    } else {
        size_t idx = distance(heights.begin(), it);
        cout << "Момент падения: t = " << times[idx]
             << " с, высота = " << heights[idx] << " м\n";
    }
    return 0;
}