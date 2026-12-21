// Optional belt pickup placement. The contact point is expressed in the
// magazine node's local coordinates, not against a particular controller.
#pragma once
#include "NiMath.h"
#include <algorithm>
#include <cmath>

namespace mrf
{
    inline bool beltGripEligible(bool enabled, bool allMagazines, int kind, bool cellFed, bool railKnown) noexcept
    {
        return enabled && railKnown && !cellFed && kind >= 0 && (allMagazines || kind == 0 || kind == 1);
    }

    struct BeltGripTuning
    {
        float height{ 2.0f }; // model units above the measured baseplate
        float side{ 0.0f };   // extra local X contact point offset
        float forward{ 0.0f };// extra local Y contact point offset
        float turn{ 180.0f };// degrees around the magazine's own longitudinal (Z) axis
    };

    inline bool finitePoint(const RE::NiPoint3& p) noexcept
    {
        return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
    }

    // A 180-degree turn changes the front/back of the model without reversing
    // its top. Recompute translation *after* turning, so the same contact point
    // remains against the palm and is not rotated around an offset origin.
    inline bool anchorBeltGrip(RE::NiTransform& pose, const RE::NiPoint3& palm,
                               const RE::NiPoint3& centerline, float bottom, float top,
                               const BeltGripTuning& tune, RE::NiPoint3* contactOut = nullptr) noexcept
    {
        if (!finitePoint(palm) || !finitePoint(centerline) || !std::isfinite(bottom) || !std::isfinite(top) ||
            !(top > bottom) || !std::isfinite(top - bottom) || !std::isfinite(pose.scale) || !(pose.scale > 0.0f) ||
            !std::isfinite(tune.height) || !std::isfinite(tune.side) || !std::isfinite(tune.forward) || !std::isfinite(tune.turn)) {
            return false;
        }
        const auto x = axisOf(pose, 0);
        const auto y = axisOf(pose, 1);
        const auto z = axisOf(pose, 2);
        if (!finitePoint(x) || !finitePoint(y) || !finitePoint(z) ||
            std::fabs(dot(x, x) - 1.0f) > 0.08f || std::fabs(dot(y, y) - 1.0f) > 0.08f ||
            std::fabs(dot(z, z) - 1.0f) > 0.08f || std::fabs(dot(x, y)) > 0.08f ||
            std::fabs(dot(x, z)) > 0.08f || std::fabs(dot(y, z)) > 0.08f || dot(cross(x, y), z) < 0.90f) {
            return false;
        }
        const RE::NiPoint3 contact{
            centerline.x + std::clamp(tune.side, -5.0f, 5.0f),
            centerline.y + std::clamp(tune.forward, -5.0f, 5.0f),
            bottom + std::clamp(tune.height, 0.0f, top - bottom)
        };
        const float angle = std::remainder(tune.turn, 360.0f) * 0.01745329252f;
        const float c = std::cos(angle), s = std::sin(angle);
        auto next = pose;
        setRows(next, x * c - y * s, x * s + y * c, z);
        next.translate = palm - directionToWorld(next, contact) * next.scale;
        if (!finitePoint(next.translate)) {
            return false;
        }
        pose = next;
        if (contactOut) {
            *contactOut = contact;
        }
        return true;
    }
}
