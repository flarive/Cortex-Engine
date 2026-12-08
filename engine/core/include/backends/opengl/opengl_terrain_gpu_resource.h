#pragma once

#include "../mesh_gpu_resource.h"

#include "../../common_defines.h"

namespace engine
{
	// GPU side
	struct OpenGLTerrainGPUResource final : public MeshGPUResource
	{
	public:
		~OpenGLTerrainGPUResource() override
		{
			if (vao)
				glDeleteBuffers(1, &vao);

			if (vbo)
				glDeleteBuffers(1, &vbo);
		}

		GLuint vao{};
		GLuint vbo{};
	};
}