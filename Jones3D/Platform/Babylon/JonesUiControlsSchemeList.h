// Added: the Controls scheme picker's rows and labels. The screen shows the two current
// keyboard-and-gamepad schemes first, an original preset only when it was active when the screen
// opened, then the custom schemes; the scheme list and its indices stay unchanged.
#ifndef JONES3D_PLATFORM_BABYLON_JONESUICONTROLSCHEMELIST_H
#define JONES3D_PLATFORM_BABYLON_JONESUICONTROLSCHEMELIST_H
#ifndef __cplusplus
#error "JonesUiControlsSchemeList.h is C++ only: it names std::string and std::vector."
#endif

#include <Jones3D/Platform/Babylon/JonesUiControls.h>

#include <cstddef>
#include <string>
#include <vector>

namespace JonesUiControlsInternal
{
    // Returned by the row and scheme-index helpers when the row or scheme is not in the list.
    inline constexpr std::size_t kNoScheme = (std::size_t)-1;

    inline constexpr std::size_t kClassicScheme = 3;
    inline constexpr std::size_t kModernScheme = 4;
    inline constexpr std::size_t kNumOriginalPresets = 3;

    // The menu label of scheme index when its stored name is pStoredName. The built-in
    // keyboard-and-gamepad schemes (kModernScheme, kClassicScheme) use their menu labels through
    // JonesUiText_Get; every other scheme returns pStoredName, or an empty string when it is null.
    std::string SchemeLabel(std::size_t index, const char* pStoredName);

    // The label of scheme index in config. Built-in indices kModernScheme and kClassicScheme use
    // their menu labels through JonesUiText_Get; every other scheme returns its stored name. An
    // index out of range returns an empty string.
    std::string SchemeLabel(const JonesControlsConfig& config, std::size_t index);

    // The scheme indices the picker shows, in row order: kModernScheme, kClassicScheme, an
    // original preset (0..kNumOriginalPresets - 1) only when model.openedScheme was that preset,
    // then every custom scheme in list order. Never contains an index >= config.numSchemes.
    std::vector<std::size_t> VisibleSchemes(const JonesUiControlsModel& model);

    // The scheme index of row, or kNoScheme when row is past the last visible row.
    std::size_t SchemeIndexAtRow(const JonesUiControlsModel& model, std::size_t row);

    // The visible row of scheme index, or kNoScheme when index is not visible.
    std::size_t RowForSchemeIndex(const JonesUiControlsModel& model, std::size_t index);
}

#endif // JONES3D_PLATFORM_BABYLON_JONESUICONTROLSCHEMELIST_H
