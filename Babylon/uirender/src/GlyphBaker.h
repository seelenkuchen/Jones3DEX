// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

// Private to the uirender module: which codepoints the painter bakes from a
// font, and how text is mapped onto them. This header is not part of the
// module's public interface.

#pragma once

#include <babylon/font/Font.h>

#include <vector>

namespace babylon::uirender::detail
{

    // One substitution a font needs because its character map lacks a
    // symbol the ui draws, such as the Choice arrows or the scroll markers.
    struct GlyphAlias
    {
        char32_t from = 0;
        char32_t to = 0;
    };

    // The codepoints one font bakes, and the fallback each ui symbol uses
    // when the font does not map it.
    struct BakedGlyphs
    {
        std::vector<char32_t> codepoints;
        std::vector<GlyphAlias> aliases;
    };

    const font::Glyph* findGlyph(const std::vector<char32_t>& codepoints,
        const std::vector<font::Glyph>& glyphs, char32_t codepoint);

    // Printable ASCII, Latin-1 and U+2022, the punctuation the font maps
    // and the Choice arrows, scroll markers and minus sign the ui module
    // draws, or the best fallback the font can show for each.
    BakedGlyphs bakedGlyphs(const font::Font& font);

    // A symbol outside the baked set draws '?'. A ui symbol the font does
    // not map is first replaced with the fallback chosen for that font.
    void normalizeCodepoints(const std::vector<char32_t>& baked,
        const std::vector<font::Glyph>& glyphs, const std::vector<GlyphAlias>& aliases,
        std::vector<char32_t>& codepoints);

}
