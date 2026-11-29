// Light shadow slot selection of the Babylon std3D backend (M11.4).
// Part of the Babylon column's std3D backend; see std3DBabylon.cpp for the overview. Adapter code: no Fixed/Added markers inside.
#include "std3DBabylonLightShadowSlots.h"

#include <std/General/std3D.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>

namespace
{
    using namespace std3DLightShadowSlots;

    // The light list of std3D_SetLights never holds more than this.
    constexpr std::size_t kMaxCandidates       = STD3D_MAXLIGHTS;
    constexpr std::size_t kMaxTrackedEntries   = kMaxTracked + kMaxCandidates;
    constexpr float       kMatchRadiusRatio    = 0.25f;
    constexpr float       kMatchDistanceSquare = kMatchDistance * kMatchDistance;

    struct Candidate
    {
        std::size_t lightIndex;
        float       worldPosition[3], minRadius, score;
    };

    struct TrackedEntry
    {
        std::size_t candidate;
        float       secAge;
    };

    bool IsFiniteVector(const float aValue[3])
    {
        return std::isfinite(aValue[0]) && std::isfinite(aValue[1]) && std::isfinite(aValue[2]);
    }

    float DistanceSquared(const float aA[3], const float aB[3])
    {
        const float dx = aA[0] - aB[0];
        const float dy = aA[1] - aB[1];
        const float dz = aA[2] - aB[2];
        return dx * dx + dy * dy + dz * dz;
    }

    // A light is "the same" when its radius moved at most a quarter relative to last pass's.
    bool RadiiMatch(float aRadius, float aPreviousRadius)
    {
        const float tolerance = kMatchRadiusRatio * aPreviousRadius;
        return aRadius >= aPreviousRadius - tolerance && aRadius <= aPreviousRadius + tolerance;
    }

    // viewToWorld is row-major with column vectors: world = M * (vx, vy, vz, 1). It is only used to
    // match lights across passes, so a missing matrix leaves the view position as the world position.
    void WorldPosition(const float aViewToWorld[16], const StdLight& light, float aOut[3])
    {
        if ( !aViewToWorld )
        {
            aOut[0] = light.vx;
            aOut[1] = light.vy;
            aOut[2] = light.vz;
            return;
        }

        for ( std::size_t row = 0; row < 3u; ++row )
        {
            aOut[row] = aViewToWorld[row * 4u + 0u] * light.vx
                + aViewToWorld[row * 4u + 1u] * light.vy
                + aViewToWorld[row * 4u + 2u] * light.vz
                + aViewToWorld[row * 4u + 3u];
        }
    }

    bool RanksBefore(const Candidate& aA, const Candidate& aB)
    {
        if ( aA.score != aB.score )
        {
            return aA.score > aB.score;
        }
        return aA.lightIndex < aB.lightIndex;
    }

    // Sorts candidate indices in rank order: higher score first, then lower light index.
    void SortCandidateIndices(const Candidate* aCandidates, std::size_t numIndices, std::size_t* aIndices)
    {
        for ( std::size_t i = 1; i < numIndices; ++i )
        {
            const std::size_t cur = aIndices[i];
            std::size_t j = i;
            while ( j > 0u && RanksBefore(aCandidates[cur], aCandidates[aIndices[j - 1u]]) )
            {
                aIndices[j] = aIndices[j - 1u];
                --j;
            }
            aIndices[j] = cur;
        }
    }

    void SortCandidates(const Candidate* aCandidates, std::size_t numCandidates, std::size_t* aOrder)
    {
        for ( std::size_t i = 0; i < numCandidates; ++i )
        {
            aOrder[i] = i;
        }
        SortCandidateIndices(aCandidates, numCandidates, aOrder);
    }

    // The nearest candidate that matches a previous world position and radius, or kMaxCandidates.
    // aExclude0 and aExclude1, when not NULL, mark candidates already claimed this pass.
    std::size_t FindMatch(const Candidate* aCandidates, std::size_t numCandidates,
        const bool* aExclude0, const bool* aExclude1, const float aWorldPosition[3], float minRadius)
    {
        std::size_t best = kMaxCandidates;
        float bestDistance = 0.0f;
        for ( std::size_t c = 0; c < numCandidates; ++c )
        {
            if ( (aExclude0 && aExclude0[c]) || (aExclude1 && aExclude1[c])
                || !RadiiMatch(aCandidates[c].minRadius, minRadius) )
            {
                continue;
            }
            const float distance = DistanceSquared(aCandidates[c].worldPosition, aWorldPosition);
            if ( !std::isfinite(distance) || distance > kMatchDistanceSquare )
            {
                continue;
            }
            if ( best == kMaxCandidates || distance < bestDistance )
            {
                best = c;
                bestDistance = distance;
            }
        }
        return best;
    }

    void ClearSlot(Slot& slot)
    {
        slot.lightIndex         = -1;
        slot.strength           = 0.0f;
        slot.worldPosition[0]   = 0.0f;
        slot.worldPosition[1]   = 0.0f;
        slot.worldPosition[2]   = 0.0f;
        slot.minRadius          = 0.0f;
    }
}

namespace std3DLightShadowSlots
{
    void Reset(State* pState)
    {
        if ( !pState )
        {
            return;
        }

        std::memset(pState, 0, sizeof(*pState));
        for ( std::size_t slotIndex = 0; slotIndex < kNumSlots; ++slotIndex )
        {
            pState->slots[slotIndex].lightIndex = -1;
        }
    }

    void Update(State* pState, const StdLight* aLights, std::size_t numLights, const float focus[3],
        const float viewToWorld[16], float secStep)
    {
        if ( !pState )
        {
            return;
        }

        if ( !std::isfinite(secStep) || secStep < 0.0f )
        {
            secStep = 0.0f;
        }

        // 1. The candidates of this pass.
        Candidate aCandidates[kMaxCandidates];
        std::size_t numCandidates = 0;
        const std::size_t numScanned = aLights ? std::min(numLights, kMaxCandidates) : 0u;
        for ( std::size_t i = 0; i < numScanned; ++i )
        {
            const StdLight& light = aLights[i];
            if ( (light.flags & STD_LIGHT_ENABLED) == 0u )
            {
                continue;
            }
            const float aViewPosition[3] = { light.vx, light.vy, light.vz };
            if ( !IsFiniteVector(aViewPosition) || !std::isfinite(light.minRadius) || light.minRadius <= 0.0f )
            {
                continue;
            }
            const float dx = light.vx - focus[0];
            const float dy = light.vy - focus[1];
            const float dz = light.vz - focus[2];
            const float distance = std::sqrt(dx * dx + dy * dy + dz * dz);
            if ( !(distance - light.minRadius <= kFocusReach) )
            {
                continue;
            }
            Candidate& candidate = aCandidates[numCandidates];
            candidate.lightIndex = i;
            WorldPosition(viewToWorld, light, candidate.worldPosition);
            candidate.minRadius  = light.minRadius;
            candidate.score      = light.minRadius / (kDistanceFloor + distance);
            ++numCandidates;
        }

        // 2. Match each occupied slot to a candidate; a slot whose light vanished frees at once.
        bool aSlotMatched[kMaxCandidates] = {};
        int  aSlotCandidate[kNumSlots];
        bool aWanted[kNumSlots] = {};
        std::fill_n(aSlotCandidate, kNumSlots, -1);
        for ( std::size_t slotIndex = 0; slotIndex < kNumSlots; ++slotIndex )
        {
            Slot& slot = pState->slots[slotIndex];
            if ( slot.lightIndex < 0 )
            {
                continue;
            }
            const std::size_t best = FindMatch(aCandidates, numCandidates, aSlotMatched, NULL,
                slot.worldPosition, slot.minRadius);
            if ( best == kMaxCandidates )
            {
                ClearSlot(slot);
                continue;
            }
            aSlotMatched[best] = true;
            aSlotCandidate[slotIndex] = (int)best;
        }

        // 3. Carry the age of tracked candidates and add the candidates seen for the first time.
        TrackedEntry aEntries[kMaxTrackedEntries];
        std::size_t numEntries = 0;
        bool aTrackedMatched[kMaxCandidates] = {};
        float aAge[kMaxCandidates];
        std::fill_n(aAge, kMaxCandidates, -1.0f);
        const std::size_t numTracked = std::min(pState->numTracked, kMaxTracked);
        for ( std::size_t t = 0; t < numTracked; ++t )
        {
            const Tracked& tracked = pState->tracked[t];
            const std::size_t best = FindMatch(aCandidates, numCandidates, aSlotMatched,
                aTrackedMatched, tracked.worldPosition, tracked.minRadius);
            if ( best == kMaxCandidates )
            {
                continue;
            }
            aTrackedMatched[best] = true;
            aEntries[numEntries].candidate = best;
            aEntries[numEntries].secAge = tracked.secAge + secStep;
            aAge[best] = aEntries[numEntries].secAge;
            ++numEntries;
        }
        for ( std::size_t c = 0; c < numCandidates; ++c )
        {
            if ( aSlotMatched[c] || aTrackedMatched[c] )
            {
                continue;
            }
            aEntries[numEntries].candidate = c;
            aEntries[numEntries].secAge = 0.0f;
            aAge[c] = 0.0f;
            ++numEntries;
        }

        // 4. Rank, then decide which slotted lights keep their slot (hysteresis).
        std::size_t aOrder[kMaxCandidates];
        std::size_t aRank[kMaxCandidates];
        SortCandidates(aCandidates, numCandidates, aOrder);
        for ( std::size_t i = 0; i < numCandidates; ++i )
        {
            aRank[aOrder[i]] = i;
        }
        float bestUnslottedEligible = 0.0f;
        for ( std::size_t c = 0; c < numCandidates; ++c )
        {
            if ( !aSlotMatched[c] && aAge[c] >= kMinAgeSeconds
                && aCandidates[c].score > bestUnslottedEligible )
            {
                bestUnslottedEligible = aCandidates[c].score;
            }
        }
        for ( std::size_t slotIndex = 0; slotIndex < kNumSlots; ++slotIndex )
        {
            if ( aSlotCandidate[slotIndex] < 0 )
            {
                continue;
            }
            const std::size_t c = (std::size_t)aSlotCandidate[slotIndex];
            aWanted[slotIndex] = aRank[c] < kNumSlots
                || aCandidates[c].score >= kKeepRatio * bestUnslottedEligible;
        }

        // 5. Wanted candidates old enough take the free slots, lowest index first, in rank order.
        std::size_t nextFree = 0;
        for ( std::size_t i = 0; i < numCandidates; ++i )
        {
            while ( nextFree < kNumSlots && aSlotCandidate[nextFree] >= 0 )
            {
                ++nextFree;
            }
            if ( nextFree >= kNumSlots )
            {
                break;
            }
            const std::size_t c = aOrder[i];
            if ( aSlotMatched[c] || aAge[c] < kMinAgeSeconds )
            {
                continue;
            }
            aSlotCandidate[nextFree] = (int)c;
            pState->slots[nextFree].lightIndex = (int)aCandidates[c].lightIndex;
            pState->slots[nextFree].strength = 0.0f;
            aWanted[nextFree] = true;
            ++nextFree;
        }

        // 6. Fade, and free a slot whose light has faded out.
        const float fadeStep = secStep / kFadeSeconds;
        for ( std::size_t slotIndex = 0; slotIndex < kNumSlots; ++slotIndex )
        {
            Slot& slot = pState->slots[slotIndex];
            if ( aSlotCandidate[slotIndex] < 0 )
            {
                ClearSlot(slot);
                continue;
            }
            const Candidate& candidate = aCandidates[aSlotCandidate[slotIndex]];
            if ( aWanted[slotIndex] )
            {
                slot.strength = std::min(1.0f, slot.strength + fadeStep);
            }
            else
            {
                slot.strength -= fadeStep;
                if ( fadeStep > 0.0f && slot.strength <= 0.0f )
                {
                    aSlotCandidate[slotIndex] = -1;
                    ClearSlot(slot);
                    continue;
                }
            }
            slot.lightIndex = (int)candidate.lightIndex;
            slot.worldPosition[0] = candidate.worldPosition[0];
            slot.worldPosition[1] = candidate.worldPosition[1];
            slot.worldPosition[2] = candidate.worldPosition[2];
            slot.minRadius = candidate.minRadius;
        }

        // 7. Keep the highest-scored candidates without a slot as the next pass's tracked list.
        bool aFinalSlotted[kMaxCandidates] = {};
        for ( std::size_t slotIndex = 0; slotIndex < kNumSlots; ++slotIndex )
        {
            if ( aSlotCandidate[slotIndex] >= 0 )
            {
                aFinalSlotted[aSlotCandidate[slotIndex]] = true;
            }
        }
        std::size_t aTrackedCandidates[kMaxTrackedEntries];
        std::size_t numTrackedCandidates = 0;
        for ( std::size_t i = 0; i < numEntries; ++i )
        {
            if ( !aFinalSlotted[aEntries[i].candidate] )
            {
                aTrackedCandidates[numTrackedCandidates++] = aEntries[i].candidate;
            }
        }
        SortCandidateIndices(aCandidates, numTrackedCandidates, aTrackedCandidates);
        const std::size_t numKeep = std::min(numTrackedCandidates, kMaxTracked);
        pState->numTracked = numKeep;
        for ( std::size_t i = 0; i < numKeep; ++i )
        {
            const std::size_t c = aTrackedCandidates[i];
            Tracked& tracked = pState->tracked[i];
            tracked.worldPosition[0] = aCandidates[c].worldPosition[0];
            tracked.worldPosition[1] = aCandidates[c].worldPosition[1];
            tracked.worldPosition[2] = aCandidates[c].worldPosition[2];
            tracked.minRadius = aCandidates[c].minRadius;
            tracked.secAge = aAge[c];
        }
        for ( std::size_t i = numKeep; i < kMaxTracked; ++i )
        {
            std::memset(&pState->tracked[i], 0, sizeof(pState->tracked[i]));
        }
    }
}
