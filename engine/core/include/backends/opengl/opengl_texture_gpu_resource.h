#pragma once

#include "../texture_gpu_resource.h"

#include "../../common_defines.h"

namespace engine
{
    class OpenGLTextureGPUResource final : public TextureGPUResource
    {
    public:
        GLuint textureID{};
        ubyte thumbnailLevel{};
    };
}
