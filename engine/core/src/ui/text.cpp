#include "../../include/ui/text.h"

#include "../../include/ui/font_loader.h"

#include "../../include/managers/filesystem_manager.h"
#include "../../include/managers/log_manager.h"

#include "../../include/renderers/renderer.h"


#include <map>
#include <algorithm>


engine::UIText::UIText()
{
    logger.trace("UIText constructor called");
}

void engine::UIText::setup(GLFWwindow* window, Renderer& renderer, const std::string& fontPath, int fontSize)
{
    if (!window)
    {
        logger.error("UIText::setup: invalid window");
        return;
    }

    m_window = window;

    // Resolve font path
    const std::string resolvedPath = FileSystemManager::getPath(fontPath);

    if (resolvedPath.empty())
    {
        logger.error("UIText: Invalid font path: {}", fontPath);
        return;
    }

    // Load font into CPU memory
    auto fontData = FontLoader::loadFont(resolvedPath, fontSize);
    if (!fontData)
    {
        logger.error("UIText: Failed to load font: {}", fontPath);
        return;
    }

    // Store CPU font data
    m_fontData = std::move(*fontData);

    // Upload font to GPU
    upload(renderer);
}

void engine::UIText::upload(Renderer& renderer)
{
    if (m_fontData.glyphs.empty())
    {
        logger.error("UIText: Cannot upload empty font");
        return;
    }

    // Upload text geometry to GPU
    m_gpuResource = renderer.uploadUIText(m_fontData);
    if (!m_gpuResource)
    {
        logger.error("UIText: Failed to upload font to GPU");
        return;
    }
}

void engine::UIText::draw(Renderer& renderer, const std::string& text, float x, float y, float scale, const Color& color)
{
    if (!m_isEnabled || !m_gpuResource || !m_window)
        return;

    int width{0}, height{0};
    glfwGetWindowSize(m_window, &width, &height);

    renderer.renderUIText(m_fontData, m_gpuResource, text, x, y, scale, color, width, height);
}

glm::vec3 engine::UIText::measure(const std::string& text, float scale) const
{
    float width = 0.0f;
    float maxHeight = 0.0f;
    float maxBearingY = 0.0f;

    for (unsigned char c : text)
    {
        const auto it = m_fontData.glyphs.find(static_cast<char32_t>(c));

        if (it == m_fontData.glyphs.end())
            continue;

        const GlyphData& glyph = it->second;

        // Advance cursor (same logic as renderFont)
        width += (static_cast<float>(glyph.advance) / 64.0f) * scale;

        // Maximum glyph height
        maxHeight = std::max(maxHeight, static_cast<float>(glyph.size.y) * scale);

        // Maximum vertical bearing
        maxBearingY = std::max(maxBearingY, static_cast<float>(glyph.bearing.y) * scale);
    }

    return { width, maxHeight, maxBearingY };
}

void engine::UIText::clean()
{
    // Release GPU resource ownership
    m_gpuResource.reset();

    // Release CPU font data
    m_fontData = FontData{};

    // Clear window reference
    m_window = nullptr;
}

engine::UIText::~UIText()
{
    logger.trace("UIText destructor called");

    clean();
}