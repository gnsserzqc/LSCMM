#pragma once

#include <iterator>
#include <cstddef>

namespace mgut {
// Return inclusive endpoints. Refuse an incomplete centered window rather than
// incrementing end(), decrementing begin(), or silently extrapolating.
template <typename Table>
bool SelectInterpolationWindow(const Table& table, typename Table::const_iterator center,
                               std::size_t half_width,
                               typename Table::const_iterator& first,
                               typename Table::const_iterator& last) {
    if (center == table.end()) return false;
    auto left = center;
    auto right = center;
    for (std::size_t index = 0; index < half_width; ++index) {
        if (left == table.begin() || std::next(right) == table.end()) return false;
        --left;
        ++right;
    }
    first = left;
    last = right;
    return true;
}
}  // namespace mgut
