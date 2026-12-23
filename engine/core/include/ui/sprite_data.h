#pragma once

#include "../common_defines.h"
#include "../textures/texture.h"

#include <memory>

namespace engine
{
    struct SpriteData
    {
        std::shared_ptr<Texture> texture{};

        glm::vec2 position{ 0.0f };
        glm::vec2 size{ 10.0f };

        float rotation{ 0.0f };

        Color color{ Colors::White };

        glm::mat4 projection{ 1.0f };
    };
}
