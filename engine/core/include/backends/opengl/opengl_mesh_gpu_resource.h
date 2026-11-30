#pragma once

#include "../mesh_gpu_resource.h"

#include "../../common_defines.h"

namespace engine
{
    class OpenGLMeshGPUResource final : public MeshGPUResource
    {
    public:
        ~OpenGLMeshGPUResource() override
        {
            if (vao)
                glDeleteVertexArrays(1, &vao);

            if (vbo)
                glDeleteBuffers(1, &vbo);

            if (ebo)
                glDeleteBuffers(1, &ebo);
        }

        GLuint vao{};
        GLuint vbo{};
        GLuint ebo{};
    };
}

