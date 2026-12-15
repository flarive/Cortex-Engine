#pragma once

#include "../misc/noncopyable.h"
#include "../shaders/shader.h"

#include "../backends/opengl/render_state.h"

#include "../backends/opengl/opengl_skybox_gpu_resource.h"

#include <vector>

namespace engine
{
    struct CubemapPayload;
    
    class Skybox final : private NonCopyable
    {
    public:
        Skybox() = default;
        ~Skybox() = default;

        CubemapPayload setup(const std::vector<std::string>& faces);

        // draws the model, and thus all its meshes
        //void draw(const glm::mat4& projection, const glm::mat4& view);


        void setGPUResource(const std::shared_ptr<SkyboxGPUResource>& resource) { m_gpuResource = resource; }
        std::shared_ptr<SkyboxGPUResource> getGPUResource() const { return m_gpuResource; }


        // optional: de-allocate all resources once they've outlived their purpose
        void clean();


    private:
        std::shared_ptr<SkyboxGPUResource> m_gpuResource{};

        //unsigned int m_cubemapTexture{}; // TO REMOVE !!!!!!
        //unsigned int m_skyboxVAO{}, m_skyboxVBO{}; // TO REMOVE !!!!!!
        //bool m_isSetup{};
        
        //std::unique_ptr<Shader> m_skyboxShader{};
    };
}