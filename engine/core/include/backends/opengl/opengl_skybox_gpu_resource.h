#pragma once

#include "../skybox_gpu_resource.h"

#include "../../common_defines.h"

namespace engine
{
    // GPU side
    class OpenGLSkyboxGPUResource final : public SkyboxGPUResource
    {
    public:
        GLuint cubemapTexture{};

        GLuint vao{};
        GLuint vbo{};

        ~OpenGLSkyboxGPUResource() override
        {
            if (vao)
                glDeleteVertexArrays(1, &vao);

            if (vbo)
                glDeleteBuffers(1, &vbo);

            if (cubemapTexture)
                glDeleteTextures(1, &cubemapTexture);
        }
    };
}