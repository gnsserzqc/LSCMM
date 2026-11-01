#include "InterpolationWindow.hpp"
#include <map>
#include <iostream>
int main() {
    const std::map<int, int> table = [] { std::map<int,int> t;
        for (int i = 0; i < 20; ++i) t[i] = i; return t; }();
    auto first = table.begin(), last = table.begin();
    if (!mgut::SelectInterpolationWindow(table, table.find(10), 5, first, last) ||
        first->first != 5 || last->first != 15) return 1;
    for (int center : {0, 4, 15, 19})
        if (mgut::SelectInterpolationWindow(table, table.find(center), 5, first, last)) return 2;
    if (mgut::SelectInterpolationWindow(table, table.end(), 5, first, last)) return 3;
    const std::map<int,int> empty;
    if (mgut::SelectInterpolationWindow(empty, empty.end(), 5, first, last)) return 4;
    std::cout << "Interpolation boundary regression passed\n";
}
