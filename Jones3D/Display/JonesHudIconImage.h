#ifndef JONES3D_DISPLAY_JONESHUDICONIMAGE_H
#define JONES3D_DISPLAY_JONESHUDICONIMAGE_H
#include <j3dcore/j3d.h>
#include <std/types.h>

J3D_EXTERN_C_START

// Added: the CPU-side item icon image: width x height pixels, four tightly packed bytes each,
// rows top first. Pixels are RGBA8: the HUD sheet and cropped images hold premultiplied colour,
// while JonesHudIconImage_Make returns straight alpha. The code is pure CPU and calls no renderer.
typedef struct sJonesHudIconImage
{
    uint32_t width;
    uint32_t height;
    uint8_t* pPixels;
} JonesHudIconImage;

typedef enum eJonesHudIconStyle
{
    JONESHUDICON_SHADED     = 0, // the model's colours, lifted when the mean luminance is dark
    JONESHUDICON_SILHOUETTE = 1, // every pixel (242, 234, 215), alpha kept
} JonesHudIconStyle;

// Frees an image's pixels and clears it. Safe on NULL, a zeroed image and twice.
void JonesHudIconImage_Free(JonesHudIconImage* pImage);

// Copies the smallest rectangle inside the given cell of pSheet whose pixels have alpha > 8 into
// pOutCrop, keeping the 4-byte pixels and their order. Returns false, zeroing pOutCrop and
// allocating nothing, for invalid arguments, a cell outside the sheet, an overflow, or a cell
// with no pixel above the threshold.
bool JonesHudIconImage_Crop(const JonesHudIconImage* pSheet,
    uint32_t cellX, uint32_t cellY, uint32_t cellWidth, uint32_t cellHeight,
    JonesHudIconImage* pOutCrop);

// Scales the premultiplied RGBA8 pSrc to fit inside a size x size RGBA8 image with a one pixel
// transparent border, keeping the aspect ratio and centring it. Downscaling uses an area average
// of the premultiplied values; upscaling uses bilinear sampling. The result has straight alpha.
// Shaded multiplies the colours when the alpha-weighted mean luminance is below 0.30; its fully
// transparent pixels are 0,0,0,0. Silhouette colours every pixel (242, 234, 215) with the source
// alpha. Returns false, zeroing pOutRgba, for NULL/zero inputs, size zero or an overflow.
bool JonesHudIconImage_Make(const JonesHudIconImage* pSrc, JonesHudIconStyle style,
    uint32_t size, JonesHudIconImage* pOutRgba);

J3D_EXTERN_C_END
#endif // JONES3D_DISPLAY_JONESHUDICONIMAGE_H
