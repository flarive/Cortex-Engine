#include "../../include/renderers/renderer.h"

#include <memory>


engine::Renderer::Renderer(GLFWwindow* window, RenderMethod method)
    : m_window(window), m_renderMethod(method)
{
    logger.trace("Renderer base constructor called");
}

void engine::Renderer::loadShaders()
{
    // no shader to load at this level
}

void engine::Renderer::initDebugPlaneGrid()
{
    m_debugPlaneGrid.init(10, 0.5f);
}

void engine::Renderer::renderDebugPlaneGrid(const glm::mat4& projection, const glm::mat4& view)
{
    m_debugPlaneGrid.draw(projection, view);
}

void engine::Renderer::updateEditorPropertySettings(int width, int height)
{
    const SceneSettings& settings = Singleton::getInstance()->sceneSettings();

    // enable/disable camera frustrum culling
    static float lastShadowMapsTexturesize = settings.shadowMapsTextureSize;
    if (lastShadowMapsTexturesize != settings.shadowMapsTextureSize)
    {
        initDepthMapFramebuffer((GLsizei)settings.shadowMapsTextureSize);
        lastShadowMapsTexturesize = settings.shadowMapsTextureSize;
    }

    // framebuffer antialiasing quality
    static ubyte lastFramebufferMsaaSamples = settings.frameBufferAntiAliasingSamplesQuality;
    if (lastFramebufferMsaaSamples != settings.frameBufferAntiAliasingSamplesQuality)
    {
        initFramebuffer(m_renderMethod, width, height, settings.frameBufferAntiAliasingSamplesQuality);
        lastFramebufferMsaaSamples = settings.frameBufferAntiAliasingSamplesQuality;
    }
}

void engine::Renderer::initFramebuffer(RenderMethod method, int width, int height, ubyte msaaSamples)
{
    if (method == RenderMethod::PBR)
    {
        initHDRColorFramebufferMSAA(width, height, msaaSamples); // HDR and AA
    }
    else if (method == RenderMethod::BlinnPhong)
    {
        initColorFramebufferMSAA(width, height, msaaSamples); // SDR and AA
    }
    else
    {
        initColorFramebuffer(width, height);
    }
}


void engine::Renderer::clean()
{
    logger.info("Cleaning up renderer base resources");

    // delete shaders
    if (screenShader) screenShader->clean();
    if (directionalDepthMapShader) directionalDepthMapShader->clean();
    if (pointDepthMapShader) pointDepthMapShader->clean();
    if (depthMapToQuadShader) depthMapToQuadShader->clean();
    if (cubeFaceDebugShader) cubeFaceDebugShader->clean();
    if (m_outlineColorShader) m_outlineColorShader->clean();
}

void engine::Renderer::setShouldSupportTessellation(bool supportTessellation)
{
    m_supportTessellation = supportTessellation;
}

engine::FrameData engine::Renderer::buildFrameData(int width, int height)
{
    engine::FrameData frame{};
    frame.projection = m_camera->getProjectionMatrix(float(width) / float(height));
    frame.view = m_camera->getViewMatrix();
    frame.viewPos = m_camera->position;

    return frame;
}

engine::Renderer::~Renderer()
{
    logger.trace("Renderer base destructor called");
}