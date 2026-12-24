#include <iostream>
#include <vector>

int main() {
    std::vector<int> v = {1, 2, 3};
    v.push_back(4);
    int& first = v[0];
    std::cout << first << '\n';
}
