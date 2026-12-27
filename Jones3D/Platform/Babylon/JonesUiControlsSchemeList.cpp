// Added: the Controls scheme picker's visible rows and labels.
#include <Jones3D/Platform/Babylon/JonesUiControlsSchemeList.h>

#include <Jones3D/Platform/Babylon/JonesControlSchemes.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>

namespace JonesUiControlsInternal
{
    std::string SchemeLabel(std::size_t index, const char* pStoredName)
    {
        if ( index == kModernScheme )
        {
            return JonesUiText_Get("Modern keyboard and gamepad");
        }
        if ( index == kClassicScheme )
        {
            return JonesUiText_Get("Classic keyboard and gamepad");
        }
        return pStoredName ? std::string(pStoredName) : std::string();
    }

    std::string SchemeLabel(const JonesControlsConfig& config, std::size_t index)
    {
        if ( index >= config.numSchemes )
        {
            return std::string();
        }
        return SchemeLabel(index, config.aSchemes[index].aName);
    }

    std::vector<std::size_t> VisibleSchemes(const JonesUiControlsModel& model)
    {
        const JonesControlsConfig& config = model.working;
        std::vector<std::size_t> schemes;
        if ( config.numSchemes > kModernScheme )
        {
            schemes.push_back(kModernScheme);
        }
        if ( config.numSchemes > kClassicScheme )
        {
            schemes.push_back(kClassicScheme);
        }
        if ( model.openedScheme < kNumOriginalPresets && model.openedScheme < config.numSchemes )
        {
            schemes.push_back(model.openedScheme);
        }

        const std::size_t numDefaults = JonesControlSchemes_GetNumDefaultSchemes();
        for ( std::size_t cur = numDefaults; cur < config.numSchemes; ++cur )
        {
            schemes.push_back(cur);
        }
        return schemes;
    }

    std::size_t SchemeIndexAtRow(const JonesUiControlsModel& model, std::size_t row)
    {
        const std::vector<std::size_t> schemes = VisibleSchemes(model);
        if ( row >= schemes.size() )
        {
            return kNoScheme;
        }
        return schemes[row];
    }

    std::size_t RowForSchemeIndex(const JonesUiControlsModel& model, std::size_t index)
    {
        const std::vector<std::size_t> schemes = VisibleSchemes(model);
        for ( std::size_t row = 0; row < schemes.size(); ++row )
        {
            if ( schemes[row] == index )
            {
                return row;
            }
        }
        return kNoScheme;
    }
}
