// Added: geometry and regression tests of the Button Layout right side. The layout test checks the
// aspect and vertical centring of the pad drawing, every callout anchor against the table, the
// channel routing and the label columns at the three window widths in English and German. The
// keyboard and mouse draw calls are compared field by field against the transcript recorded before
// the controller layout changed (JonesUiButtonLayoutKeyboardBaseline.h).
#include <doctest.h>

#include <Jones3D/Platform/Babylon/JonesControlSchemes.h>
#include <Jones3D/Platform/Babylon/JonesUiButtonLayout.h>
#include <Jones3D/Platform/Babylon/JonesUiText.h>

#include <std/General/stdControl.h>
#include <std/General/stdKeys.h>

#include <sith/Devices/sithControl.h>

#include <babylon/ui/NullPainter.h>
#include <babylon/ui/Skin.h>
#include <babylon/ui/Types.h>

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include "JonesUiButtonLayoutKeyboardBaseline.h"

namespace
{
    using babylon::ui::Color;
    using babylon::ui::NullPainter;
    using babylon::ui::RecordedCall;
    using babylon::ui::Rect;
    using babylon::ui::Skin;
    using babylon::ui::Size;
    using babylon::ui::Point;

    const std::size_t kPadSouth = STDCONTROL_JOYSTICK_GETBUTTON(0, 0);
    const std::size_t kPadEast  = STDCONTROL_JOYSTICK_GETBUTTON(0, 1);
    const std::size_t kPadWest  = STDCONTROL_JOYSTICK_GETBUTTON(0, 2);
    const std::size_t kPadNorth = STDCONTROL_JOYSTICK_GETBUTTON(0, 3);
    const std::size_t kPadLB    = STDCONTROL_JOYSTICK_GETBUTTON(0, 4);
    const std::size_t kPadRB    = STDCONTROL_JOYSTICK_GETBUTTON(0, 5);
    const std::size_t kPadBack  = STDCONTROL_JOYSTICK_GETBUTTON(0, 6);
    const std::size_t kPadStart = STDCONTROL_JOYSTICK_GETBUTTON(0, 7);
    const std::size_t kPadLS    = STDCONTROL_JOYSTICK_GETBUTTON(0, 8);
    const std::size_t kPadRS    = STDCONTROL_JOYSTICK_GETBUTTON(0, 9);
    const std::size_t kDpadLeft = STDCONTROL_JOYSTICK_GETPOVLEFT(0, 0);

    struct TableAnchor
    {
        std::size_t controlId;
        float x;
        float y;
        bool bHasVia;
        float via;
        bool bLeft;
        const char* pName;
    };

    const TableAnchor kTable[] = {
        { JONESCONFIG_JOYAXISKID_AIR, 0.21f, 0.09f, false, 0.09f, true, "Left trigger" },
        { kPadLB, 0.17f, 0.205f, false, 0.205f, true, "Left shoulder" },
        { kPadBack, 0.433f, 0.405f, true, 0.335f, true, "Back" },
        { JONESCONFIG_JOYAXISKID_UP, 0.20f, 0.43f, false, 0.43f, true, "Left stick" },
        { kPadLS, 0.21f, 0.49f, false, 0.49f, true, "Left stick press" },
        { kDpadLeft, 0.30f, 0.655f, false, 0.655f, true, "D-pad" },
        { JONESCONFIG_JOYAXISKID_GROUND, 0.79f, 0.09f, false, 0.09f, false, "Right trigger" },
        { kPadRB, 0.83f, 0.205f, false, 0.205f, false, "Right shoulder" },
        { kPadNorth, 0.783f, 0.338f, false, 0.338f, false, "Y" },
        { kPadStart, 0.572f, 0.405f, true, 0.385f, false, "Start" },
        { kPadEast, 0.848f, 0.427f, false, 0.427f, false, "B" },
        { kPadWest, 0.70f, 0.476f, false, 0.476f, false, "X" },
        { kPadSouth, 0.78f, 0.53f, false, 0.53f, false, "A" },
        { JONESCONTROLSCHEMES_JOYAXIS_RX_POS, 0.687f, 0.63f, false, 0.63f, false,
            "Right stick" },
        { kPadRS, 0.68f, 0.715f, false, 0.715f, false, "Right stick press" },
    };

    const TableAnchor* FindAnchor(std::size_t controlId)
    {
        for ( const TableAnchor& anchor : kTable )
        {
            if ( anchor.controlId == controlId )
            {
                return &anchor;
            }
        }
        return nullptr;
    }

    bool Near(float a, float b, float epsilon = 0.012f)
    {
        return std::fabs(a - b) <= epsilon;
    }

    bool PointNear(const Point& a, const Point& b, float epsilon = 0.012f)
    {
        return Near(a.x, b.x, epsilon) && Near(a.y, b.y, epsilon);
    }

    bool RectOverlap(const Rect& a, const Rect& b)
    {
        return a.x < b.x + b.width - 0.001f && b.x < a.x + a.width - 0.001f
            && a.y < b.y + b.height - 0.001f && b.y < a.y + a.height - 0.001f;
    }

    bool SegmentsCross(const JonesUiButtonLayoutSegment& a,
        const JonesUiButtonLayoutSegment& b)
    {
        const float eps = 0.001f;
        const bool bAH = std::fabs(a.a.y - a.b.y) < eps;
        const bool bBH = std::fabs(b.a.y - b.b.y) < eps;
        if ( bAH && bBH )
        {
            if ( std::fabs(a.a.y - b.a.y) > eps )
            {
                return false;
            }
            const float a0 = std::min(a.a.x, a.b.x);
            const float a1 = std::max(a.a.x, a.b.x);
            const float b0 = std::min(b.a.x, b.b.x);
            const float b1 = std::max(b.a.x, b.b.x);
            return std::min(a1, b1) - std::max(a0, b0) > eps;
        }
        if ( !bAH && !bBH )
        {
            if ( std::fabs(a.a.x - b.a.x) > eps )
            {
                return false;
            }
            const float a0 = std::min(a.a.y, a.b.y);
            const float a1 = std::max(a.a.y, a.b.y);
            const float b0 = std::min(b.a.y, b.b.y);
            const float b1 = std::max(b.a.y, b.b.y);
            return std::min(a1, b1) - std::max(a0, b0) > eps;
        }

        const JonesUiButtonLayoutSegment& h = bAH ? a : b;
        const JonesUiButtonLayoutSegment& v = bAH ? b : a;
        const float hx0 = std::min(h.a.x, h.b.x);
        const float hx1 = std::max(h.a.x, h.b.x);
        const float vy0 = std::min(v.a.y, v.b.y);
        const float vy1 = std::max(v.a.y, v.b.y);
        return v.a.x >= hx0 - eps && v.a.x <= hx1 + eps
            && h.a.y >= vy0 - eps && h.a.y <= vy1 + eps;
    }

    bool SegmentCrossesRect(const JonesUiButtonLayoutSegment& segment, const Rect& rect)
    {
        const float eps = 0.001f;
        const float x0 = std::min(segment.a.x, segment.b.x);
        const float x1 = std::max(segment.a.x, segment.b.x);
        const float y0 = std::min(segment.a.y, segment.b.y);
        const float y1 = std::max(segment.a.y, segment.b.y);
        return x1 > rect.x + eps && x0 < rect.x + rect.width - eps
            && y1 > rect.y + eps && y0 < rect.y + rect.height - eps;
    }

    JonesUiButtonLayoutAssets MakeAssets()
    {
        JonesUiButtonLayoutAssets assets;
        assets.diagram = 77;
        for ( std::size_t cur = 0; cur < std::size(kTable); ++cur )
        {
            assets.icons[kTable[cur].controlId] = 100u + (unsigned)cur;
        }
        return assets;
    }

    struct Scenario
    {
        const char* pName;
        int defaultIndex;
        bool bModern;
        bool bAllBound;
    };

    void BindAllTableInputs(JonesControlsScheme& scheme)
    {
        const std::pair<std::size_t, JonesControlActions> aBinds[] = {
            { JONESCONFIG_JOYAXISKID_AIR, (JonesControlActions)0 },
            { kPadLB, (JonesControlActions)1 },
            { kPadBack, (JonesControlActions)2 },
            { JONESCONFIG_JOYAXISKID_UP, (JonesControlActions)3 },
            { JONESCONFIG_JOYAXISKID_DOWN, (JonesControlActions)4 },
            { JONESCONFIG_JOYAXISKID_LEFT, (JonesControlActions)5 },
            { JONESCONFIG_JOYAXISKID_RIGHT, (JonesControlActions)6 },
            { kPadLS, (JonesControlActions)7 },
            { kDpadLeft, (JonesControlActions)8 },
            { STDCONTROL_JOYSTICK_GETPOVRIGHT(0, 0), (JonesControlActions)9 },
            { STDCONTROL_JOYSTICK_GETPOVUP(0, 0), (JonesControlActions)10 },
            { STDCONTROL_JOYSTICK_GETPOVDOWN(0, 0), (JonesControlActions)11 },
            { JONESCONFIG_JOYAXISKID_GROUND, (JonesControlActions)12 },
            { kPadRB, (JonesControlActions)13 },
            { kPadNorth, (JonesControlActions)14 },
            { kPadStart, (JonesControlActions)15 },
            { kPadEast, (JonesControlActions)16 },
            { kPadWest, (JonesControlActions)17 },
            { kPadSouth, (JonesControlActions)18 },
            { JONESCONTROLSCHEMES_JOYAXIS_RX_NEG, (JonesControlActions)19 },
            { JONESCONTROLSCHEMES_JOYAXIS_RX_POS, (JonesControlActions)20 },
            { JONESCONTROLSCHEMES_JOYAXIS_RY_NEG, (JonesControlActions)21 },
            { JONESCONTROLSCHEMES_JOYAXIS_RY_POS, (JonesControlActions)22 },
            { kPadRS, (JonesControlActions)23 },
        };
        for ( const auto& [controlId, action] : aBinds )
        {
            REQUIRE(JonesControlSchemes_AddBinding(&scheme, action, controlId) == 1);
        }
    }

    struct BuiltScenario
    {
        JonesControlsScheme scheme{};
        JonesControlsConfig config{};
        JonesUiButtonLayoutModel model;
    };

    BuiltScenario BuildScenario(const Scenario& scenario, bool bGerman)
    {
        JonesUiText_SetLanguage(bGerman ? JonesUiLanguage::German : JonesUiLanguage::English);
        sithControl_SetModernControlStyle(scenario.bModern);
        BuiltScenario built;
        if ( scenario.bAllBound )
        {
            std::snprintf(built.scheme.aName, sizeof(built.scheme.aName), "%s", "All bound");
            BindAllTableInputs(built.scheme);
        }
        else
        {
            REQUIRE(JonesControlSchemes_SetDefaultScheme(&built.scheme,
                (std::size_t)scenario.defaultIndex) == 1);
        }
        built.config.numSchemes = 1;
        built.config.aSchemes = &built.scheme;
        built.model.pConfig = &built.config;
        built.model.device = JonesUiButtonLayoutDevice::Controller;
        built.model.focus = JONESCONTROL_ACTION_JUMP;
        JonesUiButtonLayout_RefreshRows(built.model);
        if ( scenario.bAllBound )
        {
            const char* pLong = JonesUiText_Get(
                "Show a button hint when Indy can use something.");
            for ( std::size_t cur = 0; cur < 24u && cur < built.model.rows.size(); ++cur )
            {
                built.model.rows[cur].name = pLong;
            }
        }
        return built;
    }

    void CheckScenario(const Scenario& scenario, float width, bool bGerman)
    {
        INFO("scheme " << scenario.pName << " width " << width
            << " lang " << (bGerman ? "de" : "en"));
        BuiltScenario built = BuildScenario(scenario, bGerman);
        JonesUiButtonLayoutAssets assets = MakeAssets();
        NullPainter painter;
        Skin skin;
        skin.titleFont = 1;
        skin.textFont = 2;
        const Size canvas{ width, 480.0f };
        const JonesUiButtonLayoutGeometry geometry =
            JonesUiButtonLayout_CalloutLayoutForTest(built.model, painter, canvas, skin, assets);

        const Rect& drawing = geometry.drawing;
        CHECK(Near(drawing.width / drawing.height, 1452.0f / 940.0f, 0.002f));
        CHECK(drawing.width <= 330.0f + 0.01f);
        CHECK(drawing.width >= 80.0f - 0.01f);
        CHECK(drawing.x >= 0.0f);
        CHECK(drawing.y >= 0.0f);
        CHECK(drawing.x + drawing.width <= canvas.width + 0.01f);
        CHECK(drawing.y + drawing.height <= canvas.height + 0.01f);
        CHECK(Near(drawing.y + drawing.height * 0.5f, 264.0f));

        const Rect promptBar{ 0.0f, canvas.height - skin.canvasMargin - skin.promptHeight,
            canvas.width, skin.promptHeight };
        CHECK_FALSE(geometry.callouts.empty());
        if ( scenario.bAllBound )
        {
            CHECK(geometry.callouts.size() == std::size(kTable));
            std::size_t rightCount = 0;
            for ( const auto& callout : geometry.callouts )
            {
                const TableAnchor* pAnchor = FindAnchor(callout.controlId);
                REQUIRE(pAnchor != nullptr);
                if ( !pAnchor->bLeft )
                {
                    ++rightCount;
                }
            }
            CHECK(rightCount == 9u);
        }

        for ( std::size_t cur = 0; cur < geometry.callouts.size(); ++cur )
        {
            const JonesUiButtonLayoutCalloutGeometry& callout = geometry.callouts[cur];
            const TableAnchor* pAnchor = FindAnchor(callout.controlId);
            REQUIRE(pAnchor != nullptr);
            const Point expectedAnchor{ drawing.x + drawing.width * pAnchor->x,
                drawing.y + drawing.height * pAnchor->y };
            CHECK(PointNear(callout.anchor, expectedAnchor, 0.005f));
            CHECK_FALSE(callout.segments.empty());
            if ( !callout.segments.empty() )
            {
                CHECK(PointNear(callout.segments.back().b, expectedAnchor, 0.005f));
            }
            if ( pAnchor->bHasVia )
            {
                const Point expectedVia{ drawing.x + drawing.width * pAnchor->x,
                    drawing.y + drawing.height * pAnchor->via };
                CHECK(callout.segments.size() >= 2u);
                if ( callout.segments.size() >= 2u )
                {
                    const JonesUiButtonLayoutSegment& viaVertical =
                        callout.segments.back();
                    CHECK(Near(viaVertical.a.y, expectedVia.y, 0.01f));
                    CHECK(Near(viaVertical.b.y, expectedAnchor.y, 0.01f));
                    CHECK(Near(viaVertical.a.x, expectedAnchor.x, 0.01f));
                }
            }
            if ( pAnchor->bLeft )
            {
                CHECK(Near(drawing.x - (callout.labelRect.x + callout.labelRect.width),
                    26.0f, 0.02f));
            }
            else
            {
                CHECK(Near(callout.labelRect.x - (drawing.x + drawing.width), 26.0f, 0.02f));
            }
            CHECK(callout.labelRect.x >= 0.0f);
            CHECK(callout.labelRect.x + callout.labelRect.width <= canvas.width + 0.01f);
            CHECK(callout.labelRect.y >= 0.0f);
            CHECK(callout.labelRect.y + callout.labelRect.height <= promptBar.y + 0.01f);
            CHECK_FALSE(RectOverlap(callout.labelRect, drawing));
            CHECK_FALSE(RectOverlap(callout.labelRect, promptBar));

            for ( const JonesUiButtonLayoutSegment& segment : callout.segments )
            {
                for ( const JonesUiButtonLayoutCalloutGeometry& other : geometry.callouts )
                {
                    CHECK_FALSE(SegmentCrossesRect(segment, other.labelRect));
                }
            }
        }

        for ( std::size_t a = 0; a < geometry.callouts.size(); ++a )
        {
            const auto& calloutA = geometry.callouts[a];
            for ( std::size_t b = a + 1; b < geometry.callouts.size(); ++b )
            {
                const auto& calloutB = geometry.callouts[b];
                CHECK_FALSE(RectOverlap(calloutA.labelRect, calloutB.labelRect));
                for ( const auto& segA : calloutA.segments )
                {
                    for ( const auto& segB : calloutB.segments )
                    {
                        CHECK_FALSE(SegmentsCross(segA, segB));
                    }
                }
            }
        }

        CHECK(geometry.callouts.back().bFocused);
        std::size_t focusedCount = 0;
        for ( const auto& callout : geometry.callouts )
        {
            if ( callout.bFocused )
            {
                ++focusedCount;
            }
        }
        CHECK(focusedCount == 1u);

        painter.clearRecorded();
        JonesUiButtonLayout_Draw(built.model, painter, canvas, skin, assets);
        bool bDiagram = false;
        std::vector<Rect> dots;
        for ( const RecordedCall& call : painter.recorded() )
        {
            if ( const auto* pImage = std::get_if<babylon::ui::RecordedDrawImage>(&call) )
            {
                if ( pImage->image == assets.diagram
                    && PointNear(Point{ pImage->rect.x, pImage->rect.y },
                        Point{ drawing.x, drawing.y }, 0.01f)
                    && Near(pImage->rect.width, drawing.width, 0.01f)
                    && Near(pImage->rect.height, drawing.height, 0.01f) )
                {
                    bDiagram = true;
                }
            }
            if ( const auto* pFill = std::get_if<babylon::ui::RecordedFillRect>(&call) )
            {
                if ( Near(pFill->rect.width, 3.0f, 0.001f)
                    && Near(pFill->rect.height, 3.0f, 0.001f) )
                {
                    dots.push_back(pFill->rect);
                }
            }
        }
        CHECK(bDiagram);
        for ( const auto& callout : geometry.callouts )
        {
            bool bFound = false;
            for ( const Rect& dot : dots )
            {
                if ( PointNear(Point{ dot.x + 1.5f, dot.y + 1.5f }, callout.anchor, 0.01f) )
                {
                    bFound = true;
                    break;
                }
            }
            CHECK(bFound);
        }
        CHECK_FALSE(painter.recorded().empty());
        if ( !painter.recorded().empty() )
        {
            const auto* pLast = std::get_if<babylon::ui::RecordedFillRect>(
                &painter.recorded().back());
            REQUIRE(pLast != nullptr);
            const auto& focused = geometry.callouts.back();
            CHECK(PointNear(Point{ pLast->rect.x + 1.5f, pLast->rect.y + 1.5f },
                focused.anchor, 0.01f));
            CHECK(pLast->color.r == Color{ 1.00f, 0.82f, 0.45f, 1.00f }.r);
            CHECK(pLast->color.g == Color{ 1.00f, 0.82f, 0.45f, 1.00f }.g);
            CHECK(pLast->color.b == Color{ 1.00f, 0.82f, 0.45f, 1.00f }.b);
            CHECK(pLast->color.a == Color{ 1.00f, 0.82f, 0.45f, 1.00f }.a);
        }
    }

    void CheckKeyboardBaseline(int schemeIndex, bool bGerman, float width,
        const JonesUiButtonLayoutKeyboardBaseline::BaselineCall* pExpected,
        std::size_t count)
    {
        INFO("keyboard scheme " << schemeIndex << " width " << width
            << " lang " << (bGerman ? "de" : "en"));
        sithControl_SetModernControlStyle(true);
        JonesUiText_SetLanguage(bGerman ? JonesUiLanguage::German : JonesUiLanguage::English);
        JonesControlsScheme scheme{};
        REQUIRE(JonesControlSchemes_SetDefaultScheme(&scheme, (std::size_t)schemeIndex) == 1);
        JonesControlsConfig config{};
        config.numSchemes = 1;
        config.aSchemes = &scheme;
        JonesUiButtonLayoutModel model;
        model.pConfig = &config;
        model.device = JonesUiButtonLayoutDevice::KeyboardMouse;
        model.focus = JONESCONTROL_ACTION_JUMP;
        JonesUiButtonLayout_RefreshRows(model);
        JonesUiButtonLayoutAssets assets;
        assets.mouse = 55;
        std::size_t iconId = 100;
        for ( const JonesUiButtonLayoutRow& row : model.rows )
        {
            if ( row.controlId != kJonesUiButtonLayoutNoControl )
            {
                assets.icons[row.controlId] = iconId++;
            }
        }

        NullPainter painter;
        Skin skin;
        skin.titleFont = 1;
        skin.textFont = 2;
        JonesUiButtonLayout_Draw(model, painter, Size{ width, 480.0f }, skin, assets);
        const std::vector<RecordedCall>& recorded = painter.recorded();
        REQUIRE(recorded.size() == count);
        for ( std::size_t cur = 0; cur < count; ++cur )
        {
            const auto& expected = pExpected[cur];
            const RecordedCall& call = recorded[cur];
            if ( expected.kind == 'F' )
            {
                const auto* pFill = std::get_if<babylon::ui::RecordedFillRect>(&call);
                REQUIRE(pFill != nullptr);
                CHECK(pFill->rect.x == expected.x);
                CHECK(pFill->rect.y == expected.y);
                CHECK(pFill->rect.width == expected.w);
                CHECK(pFill->rect.height == expected.h);
                CHECK(pFill->color.r == expected.r);
                CHECK(pFill->color.g == expected.g);
                CHECK(pFill->color.b == expected.b);
                CHECK(pFill->color.a == expected.a);
            }
            else if ( expected.kind == 'I' )
            {
                const auto* pImage = std::get_if<babylon::ui::RecordedDrawImage>(&call);
                REQUIRE(pImage != nullptr);
                CHECK(pImage->image == expected.image);
                CHECK(pImage->rect.x == expected.x);
                CHECK(pImage->rect.y == expected.y);
                CHECK(pImage->rect.width == expected.w);
                CHECK(pImage->rect.height == expected.h);
            }
            else if ( expected.kind == 'T' )
            {
                const auto* pText = std::get_if<babylon::ui::RecordedDrawText>(&call);
                REQUIRE(pText != nullptr);
                CHECK(pText->font == expected.font);
                CHECK((unsigned)pText->align == expected.align);
                CHECK(pText->rect.x == expected.x);
                CHECK(pText->rect.y == expected.y);
                CHECK(pText->rect.width == expected.w);
                CHECK(pText->rect.height == expected.h);
                CHECK(pText->color.r == expected.r);
                CHECK(pText->color.g == expected.g);
                CHECK(pText->color.b == expected.b);
                CHECK(pText->color.a == expected.a);
                CHECK(pText->text == expected.pText);
            }
            else if ( expected.kind == 'P' )
            {
                const auto* pPush = std::get_if<babylon::ui::RecordedPushClip>(&call);
                REQUIRE(pPush != nullptr);
                CHECK(pPush->rect.x == expected.x);
                CHECK(pPush->rect.y == expected.y);
                CHECK(pPush->rect.width == expected.w);
                CHECK(pPush->rect.height == expected.h);
            }
            else
            {
                CHECK(std::holds_alternative<babylon::ui::RecordedPopClip>(call));
            }
        }
    }
}

TEST_CASE("the controller callout layout keeps the pad aspect, table anchors and clear lines")
{
    const Scenario aScenarios[] = {
        { "Modern default", 4, true, false },
        { "Classic gamepad default", 3, false, false },
        { "all table inputs bound with long names", 0, false, true },
    };
    const float aWidths[] = { 640.0f, 853.0f, 1147.0f };
    for ( const Scenario& scenario : aScenarios )
    {
        for ( float width : aWidths )
        {
            for ( bool bGerman : { false, true } )
            {
                CheckScenario(scenario, width, bGerman);
            }
        }
    }
    JonesUiText_SetLanguage(JonesUiLanguage::English);
    sithControl_SetModernControlStyle(true);
}

TEST_CASE("the old square drawing and anchor points fail the new layout checks")
{
    const Rect oldDrawing{ 300.0f, 108.0f, 200.0f, 200.0f };
    CHECK_FALSE(Near(oldDrawing.width / oldDrawing.height, 1452.0f / 940.0f, 0.002f));

    struct OldAnchor
    {
        std::size_t controlId;
        float x;
        float y;
    };
    const OldAnchor aOld[] = {
        { JONESCONFIG_JOYAXISKID_AIR, 0.18f, 0.08f },
        { kPadLB, 0.20f, 0.20f },
        { kPadBack, 0.38f, 0.34f },
        { JONESCONFIG_JOYAXISKID_UP, 0.38f, 0.58f },
        { kPadLS, 0.38f, 0.64f },
        { kDpadLeft, 0.24f, 0.56f },
        { JONESCONFIG_JOYAXISKID_GROUND, 0.82f, 0.08f },
        { kPadRB, 0.80f, 0.20f },
        { kPadNorth, 0.50f, 0.14f },
        { kPadStart, 0.62f, 0.34f },
        { kPadEast, 0.74f, 0.24f },
        { kPadWest, 0.38f, 0.24f },
        { kPadSouth, 0.62f, 0.24f },
        { JONESCONTROLSCHEMES_JOYAXIS_RX_POS, 0.62f, 0.58f },
        { kPadRS, 0.62f, 0.64f },
    };
    for ( const OldAnchor& old : aOld )
    {
        const TableAnchor* pExpected = FindAnchor(old.controlId);
        REQUIRE(pExpected != nullptr);
        const float dx = old.x - pExpected->x;
        const float dy = old.y - pExpected->y;
        CHECK(std::sqrt(dx * dx + dy * dy) > 0.02f);
    }
}

TEST_CASE("the keyboard and mouse draw calls match the recorded transcript")
{
    CheckKeyboardBaseline(4, false, 640.0f,
        JonesUiButtonLayoutKeyboardBaseline::kScheme4English640,
        std::size(JonesUiButtonLayoutKeyboardBaseline::kScheme4English640));
    CheckKeyboardBaseline(4, false, 853.0f,
        JonesUiButtonLayoutKeyboardBaseline::kScheme4English853,
        std::size(JonesUiButtonLayoutKeyboardBaseline::kScheme4English853));
    CheckKeyboardBaseline(4, false, 1147.0f,
        JonesUiButtonLayoutKeyboardBaseline::kScheme4English1147,
        std::size(JonesUiButtonLayoutKeyboardBaseline::kScheme4English1147));
    CheckKeyboardBaseline(4, true, 640.0f,
        JonesUiButtonLayoutKeyboardBaseline::kScheme4German640,
        std::size(JonesUiButtonLayoutKeyboardBaseline::kScheme4German640));
    CheckKeyboardBaseline(4, true, 853.0f,
        JonesUiButtonLayoutKeyboardBaseline::kScheme4German853,
        std::size(JonesUiButtonLayoutKeyboardBaseline::kScheme4German853));
    CheckKeyboardBaseline(4, true, 1147.0f,
        JonesUiButtonLayoutKeyboardBaseline::kScheme4German1147,
        std::size(JonesUiButtonLayoutKeyboardBaseline::kScheme4German1147));
    CheckKeyboardBaseline(3, false, 853.0f,
        JonesUiButtonLayoutKeyboardBaseline::kScheme3English853,
        std::size(JonesUiButtonLayoutKeyboardBaseline::kScheme3English853));
    CheckKeyboardBaseline(3, true, 853.0f,
        JonesUiButtonLayoutKeyboardBaseline::kScheme3German853,
        std::size(JonesUiButtonLayoutKeyboardBaseline::kScheme3German853));
    JonesUiText_SetLanguage(JonesUiLanguage::English);
    sithControl_SetModernControlStyle(true);
}
