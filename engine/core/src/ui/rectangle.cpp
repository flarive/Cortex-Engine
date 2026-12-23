#include "../../include/ui/rectangle.h"

#include "../../include/managers/log_manager.h"

#include <algorithm>

engine::UIRectangle::UIRectangle()
{
    logger.trace("UIRectangle constructor called");
}

void engine::UIRectangle::setup(GLFWwindow* window, Renderer& renderer)
{
    if (!window)
    {
        logger.error("UIRectangle::setup: invalid window");
        return;
    }

    m_window = window;
    m_renderer = &renderer;

    // Already uploaded
    if (m_gpuResource)
        return;

    // Create CPU-side rectangle data
    RectData rectData;

    // Upload rectangle geometry to GPU
    m_gpuResource = renderer.uploadUIRectangle(rectData);
    if (!m_gpuResource)
    {
        logger.error("UIRectangle::setup: failed to upload rectangle");
        return;
    }
}

void engine::UIRectangle::draw(const glm::vec2& position, const glm::vec2& size, float rotate, const Color& fillColor, const Color& borderColor, float borderThickness, float borderRadius)
{
    if (!m_isEnabled)
        return;

    if (!m_gpuResource)
        return;

    if (!m_window)
    {
        logger.error("UISprite::draw: window is null");
        return;
    }

    if (!m_renderer)
    {
        logger.error("UISprite::draw: renderer is null");
        return;
    }

    if (size.x <= 0.0f || size.y <= 0.0f)
        return;

    int width{ 0 }, height{ 0 };
    glfwGetWindowSize(m_window, &width, &height);

    if (width <= 0 || height <= 0)
        return;

    m_renderer->renderUIRectangle(m_gpuResource, position, size, rotate, fillColor, borderColor, borderThickness, borderRadius, glm::vec2(static_cast<float>(width), static_cast<float>(height)));
}

void engine::UIRectangle::clean()
{
    // Release GPU resource
    m_gpuResource.reset();

    // Clear window reference
    m_window = nullptr;
}

engine::UIRectangle::~UIRectangle()
{
    logger.trace("UIRectangle destructor called");
    
    clean();
}