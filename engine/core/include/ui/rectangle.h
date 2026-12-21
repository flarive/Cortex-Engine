#pragma once

#include "ui.h"

namespace engine
{
    class UIRectangle final : public UIBase
    {
    public:
        unsigned int width{};
        unsigned int height{};

        UIRectangle();
        ~UIRectangle() override;

        void setup(GLFWwindow* window, Renderer& renderer);
        void draw(Renderer& renderer, glm::vec2 position, glm::vec2 size, float rotate, const Color& fillColor, const Color& borderColor, float borderThickness = 0.02f, float borderRadius = 6.0f);

        const std::unique_ptr<Shader>& getRectShader() { return m_rectShader; }

        void clean() override;

    private:
        static std::unique_ptr<Shader> m_rectShader;

        void initRenderData();
    };
}