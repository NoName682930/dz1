#include <iostream>
#include <vector>
#include <algorithm>
using namespace std;

int main() {
    vector<double> heights = {0.0, 5.5, 12.0, 25.4, 9.9, 15.0, 3.2};

    auto new_end = remove_if(heights.begin(), heights.end(), [](double h) {
        return h < 10.0;
    });
    heights.erase(new_end, heights.end());

    cout << "Высоты >= 10 м: ";
    for (double h : heights) {
        cout << h << " ";
    }
    cout << endl;
    return 0;
}