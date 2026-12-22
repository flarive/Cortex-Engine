#pragma once



#include "font_data.h"

#include "ui.h"

namespace engine
{
    class UIText final : public UIBase
    {
    public:
        UIText();
        ~UIText() override;

        // Disable copying
        UIText(const UIText&) = delete;
        UIText& operator=(const UIText&) = delete;

        // Disable moving
        UIText(UIText&&) = delete;
        UIText& operator=(UIText&&) = delete;

        void setup(GLFWwindow* window, Renderer& renderer, const std::string& fontPath, int fontSize);

        void draw(Renderer& renderer, const std::string& text, float x, float y, float scale, const Color& color);

        glm::vec3 measure(const std::string& text, float scale = 1.0f) const;

        void clean() override;

    private:
        // CPU geometry (API-independent geometry)
        FontData m_fontData;

        // GPU resource (abstracted here)
        std::shared_ptr<engine::FontGPUResource> m_gpuResource{};

        void upload(Renderer& renderer);
    };
}
