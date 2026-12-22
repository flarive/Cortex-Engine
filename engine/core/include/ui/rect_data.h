#pragma once

#include "../common_defines.h"

#include <string>

namespace engine
{
    struct RectData final
    {
        glm::vec2 position{};
        glm::vec2 size{};

        std::array<float, 12> vertices
        {
            0.0f, 1.0f,
            1.0f, 0.0f,
            0.0f, 0.0f,

            0.0f, 1.0f,
            1.0f, 1.0f,
            1.0f, 0.0f
        };
    };
}