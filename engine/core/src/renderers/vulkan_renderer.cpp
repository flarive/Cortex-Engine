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


std::shared_ptr<engine::FontGPUResource> engine::VulkanRenderer::uploadUIText(const engine::FontData& fontData)
{
    return nullptr;
}

std::shared_ptr<engine::RectGPUResource> engine::VulkanRenderer::uploadUIRectangle(const engine::RectData& rectData)
{
    return nullptr;
}

std::shared_ptr<engine::SpriteGPUResource> engine::VulkanRenderer::uploadUISprite()
{
    return nullptr;
}

std::shared_ptr<engine::TextureGPUResource> engine::VulkanRenderer::createMTexture()
{
    return std::make_shared<VulkanTextureGPUResource>();
}

std::shared_ptr<engine::TextureGPUResource> engine::VulkanRenderer::createLUTTexture()
{
    return std::make_shared<VulkanTextureGPUResource>();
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

std::shared_ptr<engine::TextureGPUResource> engine::VulkanRenderer::uploadHDRTexture(const engine::HDRTextureData& textureData)
{
    return std::make_shared<engine::VulkanTextureGPUResource>();
}

void engine::VulkanRenderer::enableDepthTest(bool enable)
{

}

void engine::VulkanRenderer::enableStencilTest(bool enable)
{

}

void engine::VulkanRenderer::enableFaceCulling(bool enable)
{

}

void engine::VulkanRenderer::enableWireframeMode(bool enable)
{

}

void engine::VulkanRenderer::updateEditorPropertySettings(int width, int height)
{
    // backend specific settings
    const SceneSettings& settings = engine::Singleton::getInstance()->sceneSettings();

    // solid/wireframe polygons
    static bool lastRenderModeWireframe = settings.drawAsWireframe;
    if (lastRenderModeWireframe != settings.drawAsWireframe)
    {
        enableWireframeMode(settings.drawAsWireframe);
        lastRenderModeWireframe = settings.drawAsWireframe;
    }

    // enable/disable back face culling
    static bool lastEnableFaceCulling = settings.enableFaceCulling;
    if (lastEnableFaceCulling != settings.enableFaceCulling)
    {
        enableFaceCulling(settings.enableFaceCulling);
        lastEnableFaceCulling = settings.enableFaceCulling;
    }

    // common settings
    Renderer::updateEditorPropertySettings(width, height);
}


/// <summary>
/// Init a very basic frame buffer (SDR, no anti aliasing)
/// </summary>
/// <param name="width"></param>
/// <param name="height"></param>
void engine::VulkanRenderer::initColorFramebuffer(int width, int height)
{
    
}

/// <summary>
/// Init a frame buffer that will support anti aliasing
/// </summary>
/// <param name="width"></param>
/// <param name="height"></param>
void engine::VulkanRenderer::initColorFramebufferMSAA(int width, int height, const ubyte samples)
{
    
}

/// <summary>
/// Init a frame buffer that will support HDR and anti aliasing
/// </summary>
/// <param name="width"></param>
/// <param name="height"></param>
void engine::VulkanRenderer::initHDRColorFramebufferMSAA(int width, int height, const ubyte samples)
{
   
}

void engine::VulkanRenderer::initDepthMapFramebuffer(GLsizei shadowSize)
{
    
}

void engine::VulkanRenderer::initDummyCubeMap()
{

}

/// <summary>
/// Spot light and directional light only !!!!
/// </summary>
void engine::VulkanRenderer::initSpotLightDepthMapFramebuffer(GLsizei shadowSize)
{
   
}

/// <summary>
/// Omnilight only !!!!
/// </summary>
void engine::VulkanRenderer::initPointLightDepthMapFramebuffer(GLsizei shadowSize)
{

}

void engine::VulkanRenderer::computeDepthMapFramebuffer(
    GLsizei width, GLsizei height, bool enableShadows,
    GLsizei shadowMapsTextureSize, std::unique_ptr<Shader>& shader, std::unique_ptr<Shader>& shaderTessellation,
    std::function<void(std::unique_ptr<Shader>&, std::unique_ptr<Shader>&)> update)
{
    
}

/// <summary>
/// Compute a very basic frame buffer (SDR)
/// </summary>
/// <param name="settings"></param>
void engine::VulkanRenderer::computeColorFramebuffer(const SceneSettings& settings)
{
    
}

/// <summary>
/// Compute a frame buffer that will support HDR
/// </summary>
/// <param name="width"></param>
/// <param name="height"></param>
/// <param name="settings"></param>
void engine::VulkanRenderer::computeHDRColorFramebuffer(int width, int height, const SceneSettings& settings)
{

}

/// <summary>
/// Spotlight and directional lights only !!!!!
/// </summary>
void engine::VulkanRenderer::computeSpotLightDepthMapFramebuffer(std::unique_ptr<Shader>& shader, std::unique_ptr<Shader>& shaderTessellation, ushort width, ushort height, bool enableShadows, ushort shadowSize, std::function<void(std::unique_ptr<Shader>&, std::unique_ptr<Shader>&)> update, std::shared_ptr<engine::Light> light)
{
    
}


void engine::VulkanRenderer::computePointLightDepthMapFramebuffer(
    std::unique_ptr<Shader>& shader, std::unique_ptr<Shader>& shaderTessellation, ushort width, ushort height,
    bool enableShadows, ushort shadowSize, std::function<void(std::unique_ptr<Shader>&, std::unique_ptr<Shader>&)> update,
    std::shared_ptr<engine::Light> light)
{
    
}

void engine::VulkanRenderer::clean()
{
    Renderer::clean();

    logger.info("Cleaning up VulkanRenderer base resources");

}

engine::VulkanRenderer::~VulkanRenderer()
{
    logger.trace("VulkanRenderer base destructor called");
}