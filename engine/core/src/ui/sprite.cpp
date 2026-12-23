#include "../../include/ui/sprite.h"

#include "../../include/managers/texture_manager.h"
#include "../../include/managers/log_manager.h"

#include "../../include/backends/opengl/opengl_texture_gpu_resource.h"



using fsm = engine::FileSystemManager;

engine::UISprite::UISprite()
{
    logger.trace("UISprite constructor called");
}

void engine::UISprite::setup(GLFWwindow* window, Renderer& renderer, const std::string& filepath)
{
    if (!window)
    {
        logger.error("UIText::setup: invalid window");
        return;
    }

    m_window = window;
    m_renderer = &renderer;
    m_filepath = fsm::getFullPath(filepath);

    //m_texture = TextureManager::loadTexture(filepath, TextureSlot::Unknown, TextureFlag_None);

    auto onTextureLoaded =
        [this, filepath](const std::string&, std::shared_ptr<Texture> texture)
        {
            if (!texture)
                return;

            m_texture = texture;

            if (!m_texture)
            {
                logger.error("UISprite::setup: failed to load texture '{}'", filepath);
                return;
            }

            const auto& textureData = m_texture->getTextureData();
            m_width = static_cast<unsigned int>(textureData.width);
            m_height = static_cast<unsigned int>(textureData.height);

            logger.trace(
                "UISprite: texture loaded '{}', {}x{}",
                filepath,
                m_width,
                m_height
            );
        };


    TextureManager::requestLoadTextureAsync(TextureSlot::Diffuse, m_filepath, TextureFlag_None, onTextureLoaded);
}

void engine::UISprite::draw(glm::vec2 position, glm::vec2 size, float rotate, const Color& color)
{
    if (!m_isEnabled)
        return;

    if (!m_renderer)
    {
        logger.error("UISprite::draw: renderer is null");
        return;
    }

    if (!m_window)
    {
        logger.error("UISprite::draw: window is null");
        return;
    }

    if (!m_texture)
    {
        logger.warn("UISprite::draw: texture not loaded yet");
        return;
    }

    int width{ 0 }, height{ 0 };
    glfwGetWindowSize(m_window, &width, &height);

    if (width <= 0 || height <= 0)
        return;

    SpriteData spriteData{};
    spriteData.texture = m_texture;
    spriteData.position = position;
    spriteData.size = size;
    spriteData.rotation = rotate;
    spriteData.color = color;
    spriteData.projection = glm::ortho(0.0f, static_cast<float>(width), static_cast<float>(height), 0.0f);
    m_renderer->renderUISprite(spriteData);
}

void engine::UISprite::clean()
{
    m_texture.reset();

    m_filepath.clear();

    m_renderer = nullptr;
    m_window = nullptr;

    m_width = 0;
    m_height = 0;
}

engine::UISprite::~UISprite()
{
    logger.trace("UISprite destructor called");

    clean();
}