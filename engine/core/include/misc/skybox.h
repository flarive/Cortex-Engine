#pragma once

#include "../misc/noncopyable.h"
#include "../shaders/shader.h"

#include "../backends/opengl/render_state.h"

#include "../backends/opengl/opengl_skybox_gpu_resource.h"

#include "../textures/cubemap_texture_payload.h"

#include <vector>

namespace engine
{
    class Skybox final : private NonCopyable
    {
    public:
        Skybox() = default;
        ~Skybox() = default;

        void setup(const std::vector<std::string>& faces);
        
        const CubemapTexturePayload& getCPUResource() const { return m_cpuResource; }


        void setGPUResource(const std::shared_ptr<SkyboxGPUResource>& resource) { m_gpuResource = resource; }
        std::shared_ptr<SkyboxGPUResource> getGPUResource() const { return m_gpuResource; }


        // optional: de-allocate all resources once they've outlived their purpose
        void clean();


    private:
        CubemapTexturePayload m_cpuResource;
        std::shared_ptr<SkyboxGPUResource> m_gpuResource{};
    };
}