// Added: the fixed tick's game-time accumulator, split from JonesFixedTick.c so it can be driven
// without a running game. The measured clock delta is clamped, scaled, accumulated and turned
// into whole fixed steps plus an interpolation alpha.
#include "JonesFixedTick.h"

// Added: a scale outside (0, 1] (a zeroed accumulator, a negative or a NaN) means normal speed.
static double JonesFixedTick_AccumTimeScale(const JonesFixedTickAccumulator* pAccum)
{
    const double timeScale = pAccum->timeScale;
    if ( !(timeScale > 0.0 && timeScale <= 1.0) )
    {
        return 1.0;
    }

    return timeScale;
}

void JonesFixedTick_AccumReset(JonesFixedTickAccumulator* pAccum)
{
    if ( !pAccum )
    {
        return;
    }

    pAccum->bHaveClock    = false;
    pAccum->lastClockMsec = 0;
    pAccum->accumMsec     = 0.0;
    pAccum->timeScale     = 1.0;
}

int JonesFixedTick_AccumAdvance(JonesFixedTickAccumulator* pAccum, uint32_t nowMsec, bool bPaused,
    uint32_t stepMsec, int maxTicks)
{
    if ( !pAccum )
    {
        return 0;
    }

    if ( !pAccum->bHaveClock )
    {
        pAccum->bHaveClock    = true;
        pAccum->lastClockMsec = nowMsec;
        pAccum->accumMsec     = 0.0;
    }
    else
    {
        uint32_t delta = nowMsec - pAccum->lastClockMsec;
        pAccum->lastClockMsec = nowMsec;

        if ( bPaused )
        {
            pAccum->accumMsec = 0.0;
        }
        else
        {
            // Added: clamp like sithTime_Advance does (1..200 ms) so a clock loop or a stall cannot
            // feed a huge delta. The catch-up cap below then bounds the burst.
            if ( delta < 1 )
            {
                delta = 1;
            }
            else if ( delta > 200 )
            {
                delta = 200;
            }

            pAccum->accumMsec += (double)delta * JonesFixedTick_AccumTimeScale(pAccum);
        }
    }

    if ( bPaused || stepMsec == 0 )
    {
        return 0;
    }

    int numTicks = 0;
    while ( pAccum->accumMsec >= (double)stepMsec && numTicks < maxTicks )
    {
        pAccum->accumMsec -= (double)stepMsec;
        ++numTicks;
    }

    // Added: a stall longer than the catch-up budget drops the backlog instead of compounding.
    if ( pAccum->accumMsec >= (double)stepMsec )
    {
        pAccum->accumMsec = 0.0;
    }

    return numTicks;
}

float JonesFixedTick_AccumAlpha(const JonesFixedTickAccumulator* pAccum, uint32_t stepMsec)
{
    if ( !pAccum || stepMsec == 0 )
    {
        return 0.0f;
    }

    float alpha = (float)(pAccum->accumMsec / (double)stepMsec);
    if ( alpha < 0.0f )
    {
        alpha = 0.0f;
    }
    else if ( alpha > 1.0f )
    {
        alpha = 1.0f;
    }

    return alpha;
}
