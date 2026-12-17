#include "../../include/renderers/vulkan_renderer.h"


engine::VulkanRenderer::VulkanRenderer(GLFWwindow* window, RenderMethod method)
    : Renderer(window, method)
{
    logger.trace("VulkanRenderer base constructor called");
}

void engine::VulkanRenderer::loadShaders()
{
    int i = 0;
}

bool engine::VulkanRenderer::bindShaderTextures(std::unique_ptr<Shader>& shader, const std::vector<std::shared_ptr<Texture>>& textures, const std::string& meshName, int baseUnit, bool resetHasTextures)
{
    return false;
}

void engine::VulkanRenderer::unbindShaderTextures(const std::vector<std::shared_ptr<Texture>>& textures, int baseUnit) const
{
}

void engine::VulkanRenderer::renderModel(Model& model, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix, const Transform& localTransform, SharedModel* sharedModel)
{

}

void engine::VulkanRenderer::renderMesh(Mesh& mesh, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix)
{

}

void engine::VulkanRenderer::renderPrimitive(Primitive& primitive, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix, const Transform& localTransform)
{

}

void engine::VulkanRenderer::renderParticleSystem(ParticleSystem& primitive, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix, const Transform& localTransform, const glm::mat4& projection, const glm::mat4& view)
{

}

void engine::VulkanRenderer::renderTerrain(Terrain& primitive, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix, const Transform& localTransform)
{

}

void engine::VulkanRenderer::uploadMesh(Mesh& mesh)
{

}

void engine::VulkanRenderer::uploadPrimitive(Primitive& primitive)
{

}

void engine::VulkanRenderer::uploadParticleSystem(ParticleSystem& primitive)
{
    
}

void engine::VulkanRenderer::uploadTerrain(Terrain& primitive)
{

}

std::shared_ptr<engine::SkyboxGPUResource> engine::VulkanRenderer::uploadSkybox(const engine::CubemapTexturePayload& payload)
{
    return nullptr;
}

GLuint engine::VulkanRenderer::loadMTexture()
{
    return 0;
}

GLuint engine::VulkanRenderer::loadLUTTexture()
{
    return 0;
}

void engine::VulkanRenderer::uploadMeshTextures(Mesh& mesh)
{

}

void engine::VulkanRenderer::uploadPrimitiveTextures(Primitive& primitive)
{

}

void engine::VulkanRenderer::uploadEditorTexture(Texture& texture)
{

}

std::shared_ptr<engine::TextureGPUResource> engine::VulkanRenderer::uploadTexture(const engine::TextureData& textureData)
{
    return std::make_shared<engine::VulkanTextureGPUResource>();
}

std::shared_ptr<engine::TextureGPUResource> uploadHDRTexture(const engine::HDRTextureData& textureData)
{
    return std::make_shared<engine::VulkanTextureGPUResource>();
}

engine::VulkanRenderer::~VulkanRenderer()
{
    logger.trace("VulkanRenderer base destructor called");
}