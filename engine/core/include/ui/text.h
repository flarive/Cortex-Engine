#pragma once

#include <map>
#include <algorithm>

#include "font_data.h"
#include "../backends/font_gpu_resource.h"

#include "ui.h"

namespace engine
{
    class UIText final : public UIBase
    {
    public:
        UIText();
        ~UIText() override;

        void setup(GLFWwindow* window, Renderer& renderer, const std::string& fontPath, int fontSize);

        void draw(Renderer& renderer, const std::string& text, float x, float y, float scale, const Color& color);

        glm::vec3 measure(const std::string& text, float scale = 1.0f) const;

        void clean() override;

    private:
        FontData m_fontData;
        std::shared_ptr<engine::FontGPUResource> m_gpuResource{};

        void upload(Renderer& renderer);
    };
}
