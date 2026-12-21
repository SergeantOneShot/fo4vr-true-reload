// Walk the occupied entries of a sparse NiTArray without assuming its live size
// is the index of the last used slot. Kept independent of game headers for tests.
#pragma once
#include <cstddef>

namespace mrf
{
    template <class Array, class Readable, class Visit>
    bool visitOccupiedChildSlots(const Array& children, Readable&& isReadable, Visit&& visit) noexcept
    {
        constexpr std::size_t kMaxChildSlots = 1024;
        const auto count = static_cast<std::size_t>(children.size());
        const auto capacity = static_cast<std::size_t>(children.capacity());
        const auto* slots = children.data();
        if (count == 0 || count > capacity || capacity > kMaxChildSlots || !slots ||
            !isReadable(slots, capacity * sizeof(*slots))) {
            return false;
        }
        // NiTArray's size is the live entry count, and its indexed storage may
        // contain empty slots before a live one. Capacity bounds indexed access.
        std::size_t visited = 0;
        bool beyondOldBound = false;
        for (std::size_t index = 0; index < capacity && visited < count; ++index) {
            if (auto* child = slots[index].get()) {
                ++visited;
                beyondOldBound = beyondOldBound || index >= count;
                visit(child);
            }
        }
        return beyondOldBound;
    }
}
