// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include <babylon/platform/SystemInfo.h>

#include <SDL3/SDL_cpuinfo.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_loadso.h>
#include <SDL3/SDL_platform.h>
#include <SDL3/SDL_stdinc.h>

#include <cstdint>
#include <format>
#include <string_view>

namespace babylon::platform
{
namespace
{

#ifdef _WIN32

    // RTL_OSVERSIONINFOW, which needs no Windows header this way.
    struct OsVersion
    {
        std::uint32_t size;
        std::uint32_t major;
        std::uint32_t minor;
        std::uint32_t build;
        std::uint32_t platformId;
        std::uint16_t servicePack[128];
    };

    // GetVersionEx() answers what the program's manifest names; RtlGetVersion()
    // answers the truth. Wine adds its own entry point to the same library.
    std::string osVersion()
    {
        using RtlGetVersionFunction = std::int32_t(__stdcall*)(OsVersion*);
        using WineGetVersionFunction = const char*(__cdecl*)();

        SDL_SharedObject* const ntdll = SDL_LoadObject("ntdll.dll");
        if ( ntdll == nullptr )
        {
            return {};
        }
        std::string text;
        if ( const auto getVersion = reinterpret_cast<RtlGetVersionFunction>(
                SDL_LoadFunction(ntdll, "RtlGetVersion")) )
        {
            OsVersion version{};
            version.size = sizeof(version);
            if ( getVersion(&version) == 0 )
            {
                text = std::format(" {}.{}.{}", version.major, version.minor, version.build);
            }
        }
        if ( const auto getWineVersion = reinterpret_cast<WineGetVersionFunction>(
                SDL_LoadFunction(ntdll, "wine_get_version")) )
        {
            text += std::format(", Wine {}", getWineVersion());
        }
        SDL_UnloadObject(ntdll);
        return text;
    }

#else

    // The text of a small system file; empty when there is none.
    std::string readTextFile(const char* path)
    {
        std::string text;
        if ( SDL_IOStream* const stream = SDL_IOFromFile(path, "rb") )
        {
            char buffer[4096];
            text.assign(buffer, SDL_ReadIO(stream, buffer, sizeof(buffer)));
            SDL_CloseIO(stream);
        }
        return text;
    }

    // The value of a KEY="value" line of os-release.
    std::string osReleaseValue(std::string_view text, std::string_view key)
    {
        std::size_t start = 0;
        while ( start < text.size() )
        {
            const std::string_view line = text.substr(start, text.find('\n', start) - start);
            if ( line.size() > key.size() && line.starts_with(key) && line[key.size()] == '=' )
            {
                std::string_view value = line.substr(key.size() + 1);
                if ( value.size() >= 2 && value.front() == '"' && value.back() == '"' )
                {
                    value = value.substr(1, value.size() - 2);
                }
                return std::string(value);
            }
            start += line.size() + 1;
        }
        return {};
    }

    std::string osVersion()
    {
        std::string text;
        const std::string kernel = readTextFile("/proc/sys/kernel/osrelease");
        if ( const std::size_t end = kernel.find_last_not_of(" \n"); end != std::string::npos )
        {
            text = " " + kernel.substr(0, end + 1);
        }
        const std::string name = osReleaseValue(readTextFile("/etc/os-release"), "PRETTY_NAME");
        if ( !name.empty() )
        {
            text += " (" + name + ")";
        }
        return text;
    }

#endif

}

    std::string describeSystem()
    {
        return std::format("{}{}, {} CPU threads, {} MB RAM", SDL_GetPlatform(), osVersion(),
            SDL_GetNumLogicalCPUCores(), SDL_GetSystemRAM());
    }

}
