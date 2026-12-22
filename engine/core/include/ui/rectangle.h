#pragma once

#include "ui.h"

namespace engine
{
    class UIRectangle final : public UIBase
    {
    public:
        UIRectangle();
        ~UIRectangle() override;

        // Disable copying
        UIRectangle(const UIRectangle&) = delete;
        UIRectangle& operator=(const UIRectangle&) = delete;

        // Disable moving
        UIRectangle(UIRectangle&&) = delete;
        UIRectangle& operator=(UIRectangle&&) = delete;

        void setup(GLFWwindow* window, Renderer& renderer);
        void draw(Renderer& renderer, const glm::vec2& position, const glm::vec2& size, float rotate, const Color& fillColor, const Color& borderColor, float borderThickness = 0.0f, float borderRadius = 0.0f);

        void clean() override;

    private:
        // GPU resource (abstracted here)
        std::shared_ptr<RectGPUResource> m_gpuResource{};
    };
}