// Added: renders one 1280x720 healing page sample to a BMP beside the other painter samples.
// The sample uses the real painter, packaged font and button icons, with the local item icon
// stub (no game assets) and a marked and set item so the reviewer can inspect the layout.
#include "JonesUiSettingsTestSupport.h"

#include <Jones3D/Display/JonesHealthChoiceGame.h>
#include <Jones3D/Display/JonesWeaponWheelGame.h>
#include <Jones3D/Platform/Babylon/JonesHealthPageWidget.h>
#include <Jones3D/Platform/Babylon/JonesUiAssets.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelHealthHint.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelLayout.h>
#include <Jones3D/Platform/Babylon/JonesWeaponWheelWidget.h>

#include <sith/Gameplay/sithHealthChoice.h>

#include <std/Babylon/stdBabylonEvents.h>
#include <std/General/stdControl.h>

#include <babylon/files/FileSystem.h>
#include <babylon/files/SdlFileSystem.h>
#include <babylon/input/InputState.h>
#include <babylon/platform/Event.h>
#include <babylon/render/Device.h>
#include <babylon/render/SdlGpuDevice.h>
#include <babylon/render/Texture.h>
#include <babylon/ui/Painter.h>
#include <babylon/ui/Types.h>
#include <babylon/uirender/RenderPainter.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <memory>
#include <optional>
#include <vector>

namespace
{
    using namespace babylon;
    using namespace JonesUiSettingsTest;

    struct GpuCase
    {
        std::unique_ptr<render::Device> device;
        std::unique_ptr<files::FileSystem> files;
    };

    std::optional<GpuCase> CreateGpuCase()
    {
        GpuCase gpu;
        gpu.device = render::createSdlGpuDevice(nullptr);
        if ( !gpu.device )
        {
            return std::nullopt;
        }
        gpu.files = files::createSdlFileSystem();
        if ( !gpu.files )
        {
            return std::nullopt;
        }
        return gpu;
    }

    bool WriteBmp(const char* pPath, const std::vector<std::byte>& pixels,
        std::uint32_t width, std::uint32_t height)
    {
        const std::uint32_t rowBytes = width * 3u;
        const std::uint32_t padding = (4u - rowBytes % 4u) % 4u;
        const std::uint32_t imageBytes = (rowBytes + padding) * height;
        const std::uint32_t fileBytes = 14u + 40u + imageBytes;

        std::vector<std::uint8_t> header(fileBytes, 0u);
        header[0] = 'B';
        header[1] = 'M';
        const auto put32 = [&header](std::size_t offset, std::uint32_t value)
        {
            header[offset + 0u] = (std::uint8_t)(value & 0xFFu);
            header[offset + 1u] = (std::uint8_t)((value >> 8u) & 0xFFu);
            header[offset + 2u] = (std::uint8_t)((value >> 16u) & 0xFFu);
            header[offset + 3u] = (std::uint8_t)((value >> 24u) & 0xFFu);
        };
        put32(2u, fileBytes);
        put32(10u, 54u);
        put32(14u, 40u);
        put32(18u, width);
        put32(22u, height);
        header[26u] = 1u;
        header[28u] = 24u;
        put32(34u, imageBytes);

        for ( std::uint32_t y = 0; y < height; ++y )
        {
            const std::uint32_t sourceY = height - 1u - y;
            std::size_t row = 54u + (std::size_t)y * (rowBytes + padding);
            for ( std::uint32_t x = 0; x < width; ++x )
            {
                const std::size_t source = ((std::size_t)sourceY * width + x) * 4u;
                header[row + 0u] = (std::uint8_t)pixels[source + 2u];
                header[row + 1u] = (std::uint8_t)pixels[source + 1u];
                header[row + 2u] = (std::uint8_t)pixels[source + 0u];
                row += 3u;
            }
        }

        std::ofstream file(pPath, std::ios::binary | std::ios::trunc);
        if ( !file )
        {
            return false;
        }
        file.write(reinterpret_cast<const char*>(header.data()),
            (std::streamsize)header.size());
        return file.good();
    }

    struct LoaderContext
    {
        uirender::RenderPainter* pPainter = nullptr;
        files::FileSystem* pFiles = nullptr;
    };

    ui::FontId LoadFont(void* pUser, int canvasHeight)
    {
        LoaderContext* pContext = static_cast<LoaderContext*>(pUser);
        return JonesUiAssets_LoadFont(*pContext->pPainter, *pContext->pFiles,
            "fonts/Jost[wght].ttf", static_cast<float>(canvasHeight));
    }

    ui::ImageId LoadIcon(void* pUser, const char* pPath)
    {
        LoaderContext* pContext = static_cast<LoaderContext*>(pUser);
        return JonesUiAssets_LoadPng(*pContext->pPainter, *pContext->pFiles, pPath);
    }
}

TEST_CASE("the healing page renders (sample BMP)")
{
    std::optional<GpuCase> gpu = CreateGpuCase();
    if ( !gpu )
    {
        MESSAGE("skipped, no SDL GPU device");
        return;
    }

    SettingsTestContext testContext;
    stdBabylonEvents_Reset();
    ResetIconStub();
    JonesUiText_SetLanguage(JonesUiLanguage::English);
    JonesWeaponWheelGame_Reset();
    JonesWeaponWheelGame_SetActiveForTest(true, true);
    JonesWeaponWheelGame_SetOpenedByPadForTest(true, true);
    JonesWeaponWheelWidget_Reset();
    *const_cast<JonesWeaponWheelState*>(JonesWeaponWheelGame_GetState()) =
        JonesWeaponWheelState{};
    const_cast<JonesWeaponWheelState*>(JonesWeaponWheelGame_GetState())->bOpen = true;

    for ( size_t i = 0u; i < SITHHEALTHCHOICE_NUMITEMS; ++i )
    {
        g_iconStub.ids.insert(sithHealthChoice_aItems[i]);
    }
    g_iconStub.generation = 1u;

    JonesHealthChoiceSnapshot& snapshot =
        *const_cast<JonesHealthChoiceSnapshot*>(JonesHealthChoiceGame_GetSnapshot());
    snapshot = JonesHealthChoiceSnapshot{};
    snapshot.bValid = true;
    snapshot.bPageShown = true;
    snapshot.bHasPointed = true;
    snapshot.pointedPlace = 1;
    snapshot.setItem = 48;
    snapshot.bPoisoned = false;
    const int aCounts[JONESHEALTHPAGE_NUMPLACES] = { 2, 3, 1, 2, 1 };
    for ( int place = 0; place < JONESHEALTHPAGE_NUMPLACES; ++place )
    {
        snapshot.aPlaces[place].itemId = sithHealthChoice_aItems[place];
        snapshot.aPlaces[place].count = aCounts[place];
        snapshot.aPlaces[place].bCarried = true;
        snapshot.aPlaces[place].bUsable = sithHealthChoice_aItems[place] != 46;
    }

    JonesControlsScheme scheme{};
    REQUIRE(JonesControlSchemes_AddBinding(&scheme, JONESCONTROL_ACTION_HEALTH,
        STDCONTROL_JOYSTICK_GETBUTTON(0, 0)) == 1);
    REQUIRE(JonesControlSchemes_AddBinding(&scheme, JONESCONTROL_ACTION_TOGGLELIGHT,
        STDCONTROL_JOYSTICK_GETBUTTON(0, 1)) == 1);
    JonesWeaponWheelHealthHint_SetSchemeForTest(&scheme);
    input::InputState& inputState = stdBabylonEvents_InputState();
    const platform::GamepadId gamepad = 1u;
    inputState.apply(platform::GamepadConnected{ gamepad,
        platform::GamepadType::Xbox });
    inputState.apply(platform::GamepadButtonChanged{
        gamepad, platform::GamepadButton::South, true });
    inputState.apply(platform::GamepadButtonChanged{
        gamepad, platform::GamepadButton::South, false });

    constexpr std::uint32_t kWidth = 1280u;
    constexpr std::uint32_t kHeight = 720u;
    const float pixelScale = static_cast<float>(kHeight) / 480.0f;
    const float canvasWidth = 480.0f * static_cast<float>(kWidth)
        / static_cast<float>(kHeight);

    uirender::RenderPainter painter(*gpu->device);
    REQUIRE(painter.setPixelScale(pixelScale));
    const ui::FontId font = JonesUiAssets_LoadFont(painter, *gpu->files,
        "fonts/Jost[wght].ttf", 14.0f);
    REQUIRE(font != 0);

    LoaderContext loader{ &painter, gpu->files.get() };
    JonesHudWidgetFrame frame{
        painter,
        testContext.context,
        font,
        canvasWidth,
        480.0f,
        pixelScale,
        &LoadIcon,
        &loader,
        &LoadFont,
        &loader,
    };

    JonesWeaponWheelHealthHint_Prepare(frame);
    std::size_t previous = JonesHealthPageWidget_ImagesMadeForTest();
    for ( int step = 0; step < 80; ++step )
    {
        JonesHealthPageWidget_Prepare(frame, 2);
        const std::size_t made = JonesHealthPageWidget_ImagesMadeForTest();
        if ( made == previous )
        {
            break;
        }
        previous = made;
    }

    const render::TextureHandle target = gpu->device->createTexture(render::TextureDesc{
        kWidth, kHeight, 1, render::TextureFormat::Rgba8,
        render::TextureUsage::ColorTarget });
    REQUIRE_FALSE(target.isNull());
    uirender::FrameTarget frameTarget;
    frameTarget.texture = target;
    frameTarget.format = render::TextureFormat::Rgba8;
    frameTarget.load = render::LoadOp::Clear;
    frameTarget.clear = render::ClearColor{ 0.05f, 0.06f, 0.08f, 1.0f };

    REQUIRE(painter.begin(kWidth, kHeight, frameTarget));
    const JonesWeaponWheelLayout::Geometry geometry =
        JonesWeaponWheelLayout::MakeGeometry(canvasWidth, pixelScale);
    JonesHealthPageWidget_Draw(frame, geometry, 1.0f, 1.0f);
    JonesWeaponWheelHealthHint_Draw(frame, 1.0f);
    JonesHealthPageWidget_DrawCentre(frame, geometry, 1.0f);
    REQUIRE(painter.end());

    const std::vector<std::byte> pixels = gpu->device->readTexture(target, 0);
    REQUIRE(pixels.size() == (std::size_t)kWidth * kHeight * 4u);
    const bool bWritten = WriteBmp("../../../../ui-healing-page.bmp", pixels, kWidth,
        kHeight);
    gpu->device->destroyTexture(target);
    REQUIRE(bWritten);
    MESSAGE("wrote ../../../../ui-healing-page.bmp");

    JonesWeaponWheelHealthHint_SetSchemeForTest(nullptr);
    JonesWeaponWheelHealthHint_Reset();
    JonesWeaponWheelWidget_Reset();
    JonesWeaponWheelGame_SetOpenedByPadForTest(false, false);
    JonesWeaponWheelGame_SetActiveForTest(false, false);
    JonesWeaponWheelGame_Reset();
    JonesUiText_SetLanguage(JonesUiLanguage::English);
    ResetIconStub();
    stdBabylonEvents_Reset();
}
