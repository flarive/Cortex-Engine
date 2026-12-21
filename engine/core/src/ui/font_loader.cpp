#include "../../include/ui/font_loader.h"

#include <ft2build.h>
#include FT_FREETYPE_H

#include <cstddef>
#include <cstdlib>
#include <algorithm>

std::optional<engine::FontData> engine::FontLoader::loadFont(const std::string& fontPath, int fontSize)
{
    if (fontSize <= 0)
        return std::nullopt;

    FT_Library library = nullptr;

    if (FT_Init_FreeType(&library))
        return std::nullopt;

    FT_Face face = nullptr;

    if (FT_New_Face(library, fontPath.c_str(), 0, &face))
    {
        FT_Done_FreeType(library);
        return std::nullopt;
    }

    if (FT_Set_Pixel_Sizes(face, 0, fontSize))
    {
        FT_Done_Face(face);
        FT_Done_FreeType(library);
        return std::nullopt;
    }

    FontData fontData{};
    fontData.path = fontPath;
    fontData.fontSize = fontSize;

    for (unsigned int c = 0; c < 128; ++c)
    {
        if (FT_Load_Char(face, c, FT_LOAD_RENDER))
            continue;

        const FT_Bitmap& bitmap = face->glyph->bitmap;

        // This loader expects 8-bit grayscale glyphs.
        if (bitmap.pixel_mode != FT_PIXEL_MODE_GRAY)
            continue;

        GlyphData glyph{};

        glyph.size = {
            static_cast<int>(bitmap.width),
            static_cast<int>(bitmap.rows)
        };

        glyph.bearing = {
            face->glyph->bitmap_left,
            face->glyph->bitmap_top
        };

        glyph.advance = static_cast<unsigned int>(face->glyph->advance.x);

        // Handle bitmap pitch, including negative pitch.
        const int pitch = bitmap.pitch;
        const auto rowStride = static_cast<std::size_t>(std::abs(pitch));

        glyph.pixels.resize(static_cast<std::size_t>(bitmap.width) * bitmap.rows);

        if (bitmap.width > 0 &&
            bitmap.rows > 0 &&
            bitmap.buffer)
        {
            for (unsigned int row = 0; row < bitmap.rows; ++row)
            {
                const unsigned int sourceRow = pitch >= 0 ? row : bitmap.rows - 1 - row;

                const auto* source = bitmap.buffer + static_cast<std::size_t>(sourceRow) * rowStride;

                auto* destination = glyph.pixels.data() + static_cast<std::size_t>(row) * bitmap.width;

                std::copy_n(source, bitmap.width, destination);
            }
        }

        fontData.glyphs.emplace(static_cast<char32_t>(c), std::move(glyph));
    }

    FT_Done_Face(face);
    FT_Done_FreeType(library);

    return fontData;
}