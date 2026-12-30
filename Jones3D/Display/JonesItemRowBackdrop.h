// Added: platform capture of the paused frame behind the new inventory row. CaptureRequest
// takes one reduced, blurred RGBA8 copy of the back buffer when the row opens; a failed or
// unavailable read leaves no picture so the widget only darkens. GetPixels hands the copy to the
// widget, which uploads it once; Release frees it on close and on a render device change.
#ifndef JONES3D_DISPLAY_JONESITEMROWBACKDROP_H
#define JONES3D_DISPLAY_JONESITEMROWBACKDROP_H
#include <j3dcore/j3d.h>
#include <stdint.h>

J3D_EXTERN_C_START

// Added: takes one picture of the back buffer, reduced and blurred in platform code. Safe to
// call without a display or picture (leaves no picture). Replaces any earlier picture.
void JonesItemRowBackdrop_CaptureRequest(void);

// Added: the captured RGBA8 pixels and size, or NULL with zero size when there is no picture.
// The pointer stays valid until Release or the next CaptureRequest.
const uint8_t* JonesItemRowBackdrop_GetPixels(uint32_t* pWidth, uint32_t* pHeight);

// Added: drops the captured picture (CPU copy and any picture state) and counts the release.
// Safe twice and when there was no picture.
void JonesItemRowBackdrop_Release(void);

#ifdef J3D_TEST
// Added: feeds a synthetic RGBA8 frame to the capture path instead of the back buffer.
void JonesItemRowBackdrop_SetTestPixelsForTest(const uint8_t* pRgba, uint32_t width,
    uint32_t height);
uint32_t JonesItemRowBackdrop_GetMadeCountForTest(void);
uint32_t JonesItemRowBackdrop_GetReleasedCountForTest(void);
void JonesItemRowBackdrop_ResetCountsForTest(void);
#endif

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESITEMROWBACKDROP_H
