#pragma once

#include "../common_defines.h"

#include <cstdint>
#include <vector>

namespace engine
{
    /// Holds all state information relevant to a character as loaded using FreeType
    // TO REMOVE !!!!!!!!!!!!!!!!
    //struct Character final
    //{
    //    unsigned int TextureID{}; // ID handle of the glyph texture
    //    glm::ivec2   Size{};      // Size of glyph
    //    glm::ivec2   Bearing{};   // Offset from baseline to left/top of glyph
    //    unsigned int Advance{};   // Horizontal offset to advance to next glyph
    //};


    struct GlyphData final
    {
        glm::ivec2 size{};
        glm::ivec2 bearing{};

        unsigned int advance{};

        std::vector<std::uint8_t> pixels{};
    };
}