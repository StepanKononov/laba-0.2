#include "array.hpp"

#include <iostream>

int main() {
    Array<int> a;
    for (int i = 1; i <= 10; ++i) {
        a.insert(i);
    }
    for (int& value : a) {
        value *= 2;
    }
    for (auto it = a.iterator(); it.hasNext(); it.next()) {
        std::cout << it.get() << '\n';
    }
}
