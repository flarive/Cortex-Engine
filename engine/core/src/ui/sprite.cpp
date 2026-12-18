#include "../../include/ui/sprite.h"

#include "../../include/managers/texture_manager.h"
#include "../../include/managers/log_manager.h"

#include "../../include/backends/opengl/opengl_texture_gpu_resource.h"

#include <tuple>

std::unique_ptr<engine::Shader> engine::UISprite::m_spriteShader; // Define the static member

engine::UISprite::UISprite()
{
    logger.trace("UISprite constructor called");
}

void engine::UISprite::setup(GLFWwindow* window, const std::string& filepath)
{
    m_window = window;

    int width{ 0 }, height{ 0 };
    glfwGetWindowSize(m_window, &width, &height);
    
    if (!m_spriteShader)
    {
        m_spriteShader = std::make_unique<OpenGLShader>("UISpriteShader");

        if (!m_spriteShader->isInitialized())
            m_spriteShader->init("shaders/ui/sprite.vert", "shaders/ui/sprite.frag");
    }

    
    glm::mat4 projection2 = glm::ortho(0.0f, static_cast<float>(width), 0.0f, static_cast<float>(height));
    m_spriteShader->use();
    m_spriteShader->setMat4("projection", projection2);


    std::shared_ptr<Texture> spriteTex = TextureManager::loadTexture(filepath, TextureSlot::Unknown, TextureFlag_None);
    if (spriteTex)
    {
        // why OpenGLTextureGPUResource here ????????????????? Should not !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
        std::shared_ptr<OpenGLTextureGPUResource> resource = std::static_pointer_cast<OpenGLTextureGPUResource>(spriteTex->getGPUResource());
        if (!resource)
            return;

        m_texture_id = resource->getTextureID();
        width = spriteTex->getTextureData().width;
        height = spriteTex->getTextureData().height;
    }

    initRenderData();
}

void engine::UISprite::draw(glm::vec2 position, glm::vec2 size, float rotate, const Color& color)
{
    if (!m_isEnabled)
        return;

    if (!m_spriteShader->isValid()) {
        return;
    }

    if (m_VAO == 0 || m_VBO == 0) {
        return;
    }

    int width{ 0 };
    int height{ 0 };
    glfwGetWindowSize(m_window, &width, &height);
    
    // prepare transformations
    m_spriteShader->use();

    glm::mat4 projection2 = glm::ortho(0.0f, static_cast<float>(width), static_cast<float>(height), 0.0f);
    m_spriteShader->setMat4("projection", projection2);

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(position, 0.0f));  // first translate (transformations are: scale happens first, then rotation, and then final translation happens; reversed order)

    model = glm::translate(model, glm::vec3(0.5f * size.x, 0.5f * size.y, 0.0f)); // move origin of rotation to center of quad
    model = glm::rotate(model, glm::radians(rotate), glm::vec3(0.0f, 0.0f, 1.0f)); // then rotate
    model = glm::translate(model, glm::vec3(-0.5f * size.x, -0.5f * size.y, 0.0f)); // move origin back

    model = glm::scale(model, glm::vec3(size, 1.0f)); // last scale

    m_spriteShader->setMat4("model", model);

    // render textured quad
    m_spriteShader->setVec3("spriteColor", glm::vec3(color.r, color.g, color.b));

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_texture_id);

    // Send to GPU
    glBindVertexArray(m_VAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);


    if (size.x != 1.0f && size.y != 1.0f)
    {
        // set sprite size to scaled display size
        width = static_cast<int>(size.x);
        height = static_cast<int>(size.y);
    }
}

void engine::UISprite::initRenderData()
{
    // configure VAO/VBO
    //unsigned int VBO{};
    float vertices[] = {
        // pos      // tex
        0.0f, 1.0f, 0.0f, 1.0f,
        1.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f,

        0.0f, 1.0f, 0.0f, 1.0f,
        1.0f, 1.0f, 1.0f, 1.0f,
        1.0f, 0.0f, 1.0f, 0.0f
    };

    glGenVertexArrays(1, &m_VAO);
    glGenBuffers(1, &m_VBO);

    glBindBuffer(GL_ARRAY_BUFFER, m_VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // Send to GPU
    glBindVertexArray(m_VAO);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void engine::UISprite::clean()
{
    glDeleteTextures(1, &m_texture_id);

    m_spriteShader->clean();
}

engine::UISprite::~UISprite()
{
    glDeleteVertexArrays(1, &m_VAO);

    logger.trace("UISprite destructor called");
}