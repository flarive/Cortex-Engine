#pragma once

#include <string>
#include <optional>

#include "font_data.h"

namespace engine
{
    class FontLoader final
    {
    public:
        static std::optional<FontData> loadFont(
            const std::string& fontPath,
            int fontSize
        );
    };
}
