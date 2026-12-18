#pragma once

#include "../texture_gpu_resource.h"

#include "../../common_defines.h"

namespace engine
{
    class OpenGLTextureGPUResource final : public TextureGPUResource
    {
    public:
        OpenGLTextureGPUResource(GLuint _textureID) : m_textureID(_textureID) {}
        OpenGLTextureGPUResource(GLuint _textureID, ubyte _thumbnailLevel) : m_textureID(_textureID), m_thumbnailLevel(_thumbnailLevel) {}
        ~OpenGLTextureGPUResource() override
        {
            if (m_textureID != 0)
            {
                glDeleteTextures(1, &m_textureID);
                m_textureID = 0;
            }
        }

        GLuint getTextureID() const { return m_textureID; }
        ubyte getThumbnailLevel() const { return m_thumbnailLevel; }

        OpenGLTextureGPUResource(const OpenGLTextureGPUResource&) = delete;
        OpenGLTextureGPUResource& operator=(const OpenGLTextureGPUResource&) = delete;
    
    private:
        GLuint m_textureID{};
        ubyte m_thumbnailLevel{};
    };
}
