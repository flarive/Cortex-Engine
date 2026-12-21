#pragma once

#include "glyph_data.h"

#include <unordered_map>
#include <string>

namespace engine
{
    struct FontData final
    {
        std::string path{};
        int fontSize{};

        std::unordered_map<char32_t, GlyphData> glyphs{};
    };
}