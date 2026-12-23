#pragma once

#include "../font_gpu_resource.h"

#include "../../common_defines.h"

#include <unordered_map>

namespace engine
{
    class OpenGLFontGPUResource final : public FontGPUResource
    {
    public:
        OpenGLFontGPUResource() = default;
        ~OpenGLFontGPUResource() override = default;

        OpenGLFontGPUResource(const OpenGLFontGPUResource&) = delete;
        OpenGLFontGPUResource& operator=(const OpenGLFontGPUResource&) = delete;

        std::unordered_map<char32_t, GLuint> glyphTextures{};

        GLuint VAO = 0;
        GLuint VBO = 0;

        // Call while the owning OpenGL context is current.
        void clean()
        {
            for (const auto& [character, texture] : glyphTextures)
            {
                if (texture != 0)
                    glDeleteTextures(1, &texture);
            }

            glyphTextures.clear();

            if (VBO != 0)
            {
                glDeleteBuffers(1, &VBO);
                VBO = 0;
            }

            if (VAO != 0)
            {
                glDeleteVertexArrays(1, &VAO);
                VAO = 0;
            }
        }
    };


    class OpenGLRectGPUResource final : public RectGPUResource
    {
    public:
        OpenGLRectGPUResource() = default;
        ~OpenGLRectGPUResource() override
        {
            if (VBO != 0)
            {
                glDeleteBuffers(1, &VBO);
                VBO = 0;
            }

            if (VAO != 0)
            {
                glDeleteVertexArrays(1, &VAO);
                VAO = 0;
            }
        }

        OpenGLRectGPUResource(const OpenGLRectGPUResource&) = delete;
        OpenGLRectGPUResource& operator=(const OpenGLRectGPUResource&) = delete;

        GLuint VAO = 0;
        GLuint VBO = 0;
    };


    class OpenGLSpriteGPUResource final : public SpriteGPUResource
    {
    public:
        GLuint VAO{ 0 };
        GLuint VBO{ 0 };

        GLsizei vertexCount{ 0 };

        OpenGLSpriteGPUResource() = default;
        ~OpenGLSpriteGPUResource() override
        {
            if (VBO != 0)
            {
                glDeleteBuffers(1, &VBO);
                VBO = 0;
            }

            if (VAO != 0)
            {
                glDeleteVertexArrays(1, &VAO);
                VAO = 0;
            }
        }
    };
    

}