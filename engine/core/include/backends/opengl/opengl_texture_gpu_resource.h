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


        OpenGLTextureGPUResource() = default;
        OpenGLTextureGPUResource(GLuint _textureID) : textureID(_textureID) {}
        OpenGLTextureGPUResource(GLuint _textureID, ubyte _thumbnailLevel) : textureID(_textureID), thumbnailLevel(_thumbnailLevel) {}
     

        ~OpenGLTextureGPUResource() override
        {
            if (textureID != 0)
            {
                glDeleteTextures(1, &textureID);
                textureID = 0;
            }
        }

        OpenGLTextureGPUResource(const OpenGLTextureGPUResource&) = delete;
        OpenGLTextureGPUResource& operator=(const OpenGLTextureGPUResource&) = delete;
    };
}
