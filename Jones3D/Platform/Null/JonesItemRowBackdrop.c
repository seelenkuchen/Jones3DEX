// Added: the Null platform's paused-frame capture for the new inventory row; see
// JonesItemRowBackdrop.h. Without a display there is no picture, so the widget only darkens.
#include <Jones3D/Display/JonesItemRowBackdrop.h>

#include <stddef.h>

void JonesItemRowBackdrop_CaptureRequest(void)
{
}

const uint8_t* JonesItemRowBackdrop_GetPixels(uint32_t* pWidth, uint32_t* pHeight)
{
    if ( pWidth )
    {
        *pWidth = 0u;
    }
    if ( pHeight )
    {
        *pHeight = 0u;
    }
    return NULL;
}

void JonesItemRowBackdrop_Release(void)
{
}

#ifdef J3D_TEST
void JonesItemRowBackdrop_SetTestPixelsForTest(const uint8_t* pRgba, uint32_t width,
    uint32_t height)
{
    (void)pRgba;
    (void)width;
    (void)height;
}

uint32_t JonesItemRowBackdrop_GetMadeCountForTest(void)
{
    return 0u;
}

uint32_t JonesItemRowBackdrop_GetReleasedCountForTest(void)
{
    return 0u;
}

void JonesItemRowBackdrop_ResetCountsForTest(void)
{
}
#endif
