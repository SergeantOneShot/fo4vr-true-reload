// State helpers for a drawn magazine that enters the well before Papyrus
// completes the request to create its physical counterpart.
#pragma once
#include <algorithm>
#include <cstdint>

namespace mrf
{
    // A genuinely separate spare or a magazine already let go still belongs
    // to the pending physical-object path; never consume either here.
    inline std::int32_t takeDrawnMagazineToken(std::int32_t& token, bool spare, bool dropped) noexcept
    {
        if (token <= 0 || spare || dropped) {
            return 0;
        }
        const auto old = token;
        token = 0;
        return old;
    }

    // The pending map is authoritative for positive magazine tokens. Remove
    // the request and its pose and erase only matching queued spawn commands.
    // The caller holds the script bridge lock while changing the shared queue.
    template <class PendingMap, class FreshMap, class Queue>
    void retireMagazineToken(std::int32_t token, int spawnType, PendingMap& pending, FreshMap& fresh, Queue& queue)
    {
        if (token <= 0) {
            return;
        }
        pending.erase(token);
        fresh.erase(token);
        queue.erase(std::remove_if(queue.begin(), queue.end(), [=](const auto& command) {
            return command.type == spawnType && command.token == token;
        }), queue.end());
    }

    inline bool obsoleteMagazineReply(std::int32_t token, bool pending) noexcept
    {
        return token > 0 && !pending;
    }
}
