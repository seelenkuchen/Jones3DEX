#ifndef STD_STDDISPLAY_H
#define STD_STDDISPLAY_H
#include <j3dcore/j3d.h>
#include <std/types.h>

J3D_EXTERN_C_START

// Added: M9.23 presentation frame pacing. 0 presents with V-Sync, a positive
// value is a cap in frames per second with V-Sync off, and -1 is unlimited with
// V-Sync off. Read by the Babylon display when it starts and changed at once by
// the adapter's setter.
#define STDDISPLAY_CFG_FRAMELIMIT "engine.renderer.frameLimit"

typedef void (*tDisplayDevicePreResetCallback)(tSysDevice3D*);
typedef bool (*tDisplayDevicePostResetCallback)(tSysDevice3D*);
typedef void (*tDisplayDeviceReleaseCallback)(tSysDevice3D*);

extern tVBuffer stdDisplay_g_frontBuffer;
extern tVBuffer stdDisplay_g_backBuffer;

int stdDisplay_Startup(void);
void stdDisplay_Shutdown(void);

int J3DAPI stdDisplay_Open(size_t deviceNum);
bool stdDisplay_IsOpen(void); // Added

// Added: true from the moment the graphics card stops responding or goes away. It stays true: nothing
// is drawn any more and the program has to end (wkernel_PeekProcessEvents then answers 1). Can be
// asked at any time, also before the display is started. This is a query, not recorded in a render
// capture. Always false without a graphics card (the Null column).
bool stdDisplay_IsDeviceLost(void);

void stdDisplay_Close(void);

size_t stdDisplay_GetAdapterNum(size_t deviceNum);

tSysDisplayDevice* stdDisplay_GetSystemDevice(void); // Can be retrieved after display system is opened

int J3DAPI stdDisplay_CreateZBuffer(const tSysPixelFormat* pPixelFormat, int bSystemMemory);

void stdDisplay_DisableVSync(bool bDisable); // Added

int stdDisplay_Update(void); // Flips back & front buffers

void J3DAPI stdDisplay_Refresh(int bReload); // If called with bReload = true it will re-set the current video mode

void stdDisplay_RegisterDevicePreResetCallback(tDisplayDevicePreResetCallback pCallback);   // Added, Register callback which is called when display device is about to reset
void stdDisplay_RegisterDevicePostResetCallback(tDisplayDevicePostResetCallback pCallback); // Added, Register callback which is called after display device has been reset
void stdDisplay_RegisterDeviceReleaseCallback(tDisplayDeviceReleaseCallback pCallback);     // Added, Register callback which is called when display device is about to be released

size_t stdDisplay_GetNumDevices(void);
int J3DAPI stdDisplay_GetDevice(size_t deviceNum, StdDisplayDevice* pDest); // Copies display  device at deviceNum to pDest
int J3DAPI stdDisplay_GetCurrentDevice(StdDisplayDevice* pDevice); // Copies current display device to pDest
const StdDisplayDevice* stdDisplay_GetAllDevices(void); // Added

int J3DAPI stdDisplay_SetMode(size_t modeNum, int bFullscreen, size_t numBackBuffers); // Sets current video mode
void stdDisplay_ClearMode(void); // Clears current video mode

size_t stdDisplay_GetNumVideoModes(void);
int J3DAPI stdDisplay_GetVideoMode(size_t modeNum, StdVideoMode* pDestMode); // Copies video mode at modeNum to pDestMode
int J3DAPI stdDisplay_GetCurrentVideoMode(StdVideoMode* pDisplayMode);  // Copies current video mode to pDestMode

// Added: the display's current desktop mode in pixels, for a first run's fullscreen default.
// Returns 0 on success and fills pDestMode; returns 1 when the column has no display to ask (the
// Null/headless column) or pDestMode is NULL, leaving pDestMode unchanged. pDestMode's color
// info is the desktop format (32-bit). This is a query and does not open or change a mode.
int J3DAPI stdDisplay_GetDesktopMode(StdVideoMode* pDestMode);

tVBuffer* J3DAPI stdDisplay_VBufferNew(const tRasterInfo* pRasterInfo, int bUseVSurface, int bUseVideoMemory); //bUseVSurface - creates surface in system surface, otherwise in app memory is allocated
void J3DAPI stdDisplay_VBufferFree(tVBuffer* pVBuffer);
int J3DAPI stdDisplay_VBufferLock(tVBuffer* pVBuffer);
int stdDisplay_VBufferLockReadOnly(tVBuffer* pVBuffer); // Added
int J3DAPI stdDisplay_VBufferUnlock(tVBuffer* pVBuffer);
int J3DAPI stdDisplay_VBufferFill(tVBuffer* pVBuffer, uint32_t dwFillColor, const StdRect* pRect);
tVBuffer* J3DAPI stdDisplay_VBufferConvertColorFormat(const ColorInfo* pDesiredColorFormat, tVBuffer* pSrc, int bColorKey, LPDDCOLORKEY pColorKey);

int J3DAPI stdDisplay_GetTextureMemory(size_t* pTotal, size_t* pFree);
int J3DAPI stdDisplay_GetTotalMemory(size_t* pTotal, size_t* pFree);

void J3DAPI stdDisplay_GetBackBufferSize(uint32_t* pWidth, uint32_t* pHeight);
int J3DAPI stdDisplay_BackBufferFill(uint32_t color, const StdRect* lpRect);
int J3DAPI stdDisplay_SaveScreen(const char* pFilename);

// Added: writes the flight recorder's ring oldest to newest as frame-0000.bmp plus index.txt into
// pDirectory, which is created when missing. Returns false, with a log line, when the recorder is
// off or empty or a write fails.
bool stdDisplay_SaveFlightRecorder(const char* pDirectory);

// Added: the directory Shift+F12 writes bug reports to, from JONES3D_REPORT_DIR. Returns NULL when
// the variable is unset or empty. The pointer is valid until the next call.
const char* stdDisplay_GetBugReportDir(void);

void J3DAPI stdDisplay_SetDefaultResolution(uint32_t width, uint32_t height);

tSysDrawContext stdDisplay_GetFrontBufferDC(void);
void J3DAPI stdDisplay_ReleaseFrontBufferDC(tSysDrawContext hdc);

tSysDrawContext stdDisplay_GetBackBufferDC(void);
void J3DAPI stdDisplay_ReleaseBackBufferDC(tSysDrawContext hdc);

int stdDisplay_FlipToGDISurface(void);

// Added: Returns 0 on success, non-zero when the clipper could not be set or removed.
int J3DAPI stdDisplay_SetBufferClipper(int bFrontBuffer);
// Altered: Returns int instead of HRESULT, 0 is success.
int J3DAPI stdDisplay_RemoveBufferClipper(int bFrontBuffer);

int stdDisplay_CanRenderWindowed(void);
int stdDisplay_IsFullscreen(void);

int J3DAPI stdDisplay_LockBackBuffer(void** ppSurface, uint32_t* pWidth, uint32_t* pHeight, int32_t* pPitch);
int stdDisplay_LockBackBufferReadOnly(void** ppSurface, uint32_t* pWidth, uint32_t* pHeight, int32_t* pPitch); // Added
void stdDisplay_UnlockBackBuffer(void);

uint32_t J3DAPI stdDisplay_EncodeFromRGB565(uint16_t pixel);

void stdDisplay_ResetGlobals(void);

J3D_EXTERN_C_END
#endif // STD_STDDISPLAY_H
