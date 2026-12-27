// Added: the Modern step hold timing and latch (ADR-0029, amendment 2026-12-27).
#include "sithModernStepHold.h"

void sithModernStepHold_Clear(SithModernStepHold* pState)
{
    if ( !pState )
    {
        return;
    }

    *pState = (SithModernStepHold){ 0 };
}

void sithModernStepHold_Interrupt(SithModernStepHold* pState)
{
    if ( !pState )
    {
        return;
    }

    pState->secHeld    = 0.0f;
    pState->bLatched   = true;
    pState->bRepeating = false;
    pState->bBlocked   = false;
    pState->lastStep   = SITHMODERNSTEP_NONE;
}

void sithModernStepHold_NoteAttempt(SithModernStepHold* pState, SithModernStep step, bool bStarted)
{
    if ( !pState )
    {
        return;
    }

    pState->bLatched = true;
    pState->lastStep = step;
    if ( bStarted )
    {
        pState->bRepeating = true;
        pState->bBlocked   = false;
    }
    else
    {
        pState->bRepeating = false;
        pState->bBlocked   = true;
    }
}

void sithModernStepHold_NoteBlocked(SithModernStepHold* pState)
{
    if ( !pState )
    {
        return;
    }

    pState->bRepeating = false;
    pState->bBlocked   = true;
}

SithModernStepHoldAction sithModernStepHold_Update(SithModernStepHold* pState,
    const SithModernStepHoldInput* pIn)
{
    if ( !pState || !pIn || pIn->step == SITHMODERNSTEP_NONE )
    {
        return SITHMODERNSTEPHOLD_NONE;
    }

    if ( pIn->secDeltaTime > 0.0f )
    {
        pState->secHeld += pIn->secDeltaTime;
    }

    // Added: a new direction while holding is a fresh attempt after a blocked step.
    if ( pState->bBlocked
        && pState->lastStep != SITHMODERNSTEP_NONE
        && pState->lastStep != pIn->step )
    {
        pState->bBlocked   = false;
        pState->bRepeating = pState->bLatched;
        pState->lastStep   = pIn->step;
    }

    if ( pIn->bStepRunning )
    {
        return SITHMODERNSTEPHOLD_NONE;
    }

    if ( pState->bLatched )
    {
        if ( pState->bRepeating
            && !pState->bBlocked
            && pState->secHeld >= SITHMODERNSTEPHOLD_HOLD_SECONDS - 0.0001f )
        {
            return SITHMODERNSTEPHOLD_START_REPEAT;
        }

        return SITHMODERNSTEPHOLD_NONE;
    }

    return SITHMODERNSTEPHOLD_START_FIRST;
}
