#pragma once

#include "ui.h"

#include "sprite_data.h"

#include <memory>
#include <string>

namespace engine
{
    class Renderer;
    class Texture;

    class UISprite final : public UIBase
    {
    public:
        UISprite();
        ~UISprite() override;

        void setup(GLFWwindow* window, Renderer& renderer, const std::string& filepath);
        void draw(glm::vec2 position, glm::vec2 size = glm::vec2(10.0f, 10.0f), float rotate = 0.0f, const Color& color = Colors::White);

        void clean() override;

    private:
        Renderer* m_renderer{ nullptr };
        
        std::string m_filepath{};

        unsigned int m_width{};
        unsigned int m_height{};

        std::shared_ptr<Texture> m_texture{};
    };
}
