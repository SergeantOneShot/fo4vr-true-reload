// Pure grip-admission policy for the empty-chamber, seated-magazine case.
// Keep the existing lock/return/chambering sequence in Playback.cpp.
#pragma once

namespace mrf
{
    struct RackGripInput
    {
        bool lockedReload{};      // slide locked, new seated magazine, chamber empty
        bool tracked{};
        bool grip{};
        bool racking{};
        bool rockOnBolt{};
        bool rockWasOnBolt{};
        bool rockOnMagazine{};
        bool magInHand{};         // magazine still carried or on its rail
        bool realMagPending{};    // a real magazine still owned/pending
        bool railAuto{};
        bool hiddenGrip{};
        bool armedSlide{};
        bool seatDelayPassed{};
    };

    struct RackGripDecision
    {
        bool handBusy{};
        bool rockTook{};
        bool recoverHeldBolt{};
        bool clearStaleHook{};
    };

    constexpr RackGripDecision decideRackGrip(const RackGripInput& v) noexcept
    {
        // A real magazine or an actual magazine grip always wins. Do not
        // bypass the short seating delay, nor infer a slide grab from a
        // generic ROCK support grip. ROCK must explicitly report our bolt.
        const bool magBusy = v.magInHand || v.realMagPending;
        const bool recover = v.lockedReload && !v.racking && v.tracked && v.grip &&
                             v.rockOnBolt && !v.rockOnMagazine && !magBusy &&
                             !v.railAuto && v.seatDelayPassed;
        const bool busy = magBusy || (v.hiddenGrip && !v.armedSlide && !recover);
        const bool took = v.rockOnBolt && (!v.rockWasOnBolt || recover) && v.tracked &&
                          v.grip && !busy && !v.railAuto && v.seatDelayPassed;
        return { busy, took, recover && v.rockWasOnBolt, recover && v.hiddenGrip && !v.armedSlide };
    }
}
