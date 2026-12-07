#pragma once

#include "../mesh_gpu_resource.h"

#include "../../common_defines.h"

namespace engine
{
	// GPU side
	struct OpenGLParticleGPUResource final : public OpenGLMeshGPUResource
	{
	public:
		~OpenGLParticleGPUResource() override
		{
			if (instanceVbo)
				glDeleteBuffers(1, &instanceVbo);
		}

		GLuint instanceVbo{};
	};
}