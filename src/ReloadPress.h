// Patch 5: contextual Accept gesture. Pure logic, no game/ROCK headers.
#pragma once

namespace mrf
{
    enum class ReloadRoute { NeedRelease, Idle, Gameplay, Reload, Consumed };
    struct ReloadPress
    {
        struct Event { bool down{}, tap{}, hold{}; };
        ReloadRoute route{ ReloadRoute::NeedRelease };
        double since{};

        void reset() noexcept { route = ReloadRoute::NeedRelease; since = 0; }

        // "gameplay" is a native activation target. Once it owns a press,
        // moving the pointer away cannot turn its release into a reload.
        // Unavailable input cancels the gesture, rather than imitating release.
        Event step(bool available, bool down, bool gameplay, double now,
                   double holdSeconds, bool canHold = true) noexcept
        {
            if (!available) { reset(); return {}; }
            if (route == ReloadRoute::NeedRelease) {
                if (!down) route = ReloadRoute::Idle;
                return {};
            }
            if (route == ReloadRoute::Idle) {
                if (!down) return {};
                since = now;
                route = gameplay ? ReloadRoute::Gameplay : ReloadRoute::Reload;
            }
            if (route == ReloadRoute::Gameplay) {
                if (!down) route = ReloadRoute::Idle;
                return {};
            }
            if (route == ReloadRoute::Consumed) {
                if (!down) route = ReloadRoute::Idle;
                return {down, false, false};
            }
            // If the pointer lands on an interaction before a reload commits,
            // err on the side of not ejecting. No deferred tap on release.
            if (gameplay) {
                route = down ? ReloadRoute::Gameplay : ReloadRoute::Idle;
                return {};
            }
            if (now - since >= holdSeconds) {
                route = down ? ReloadRoute::Consumed : ReloadRoute::Idle;
                return {down, false, canHold};
            }
            if (!down) {
                route = ReloadRoute::Idle;
                return {false, true, false};
            }
            return {true, false, false};
        }
    };
}
