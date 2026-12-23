#pragma once

#include "../misc/noncopyable.h"
#include "../common_defines.h"
#include "../misc/colors.h"

#include "../backends/opengl/opengl_helper.h"

#include "../shaders/shader.h"
#include "../shaders/opengl_shader.h"

#include "../backends/font_gpu_resource.h"

#include "../renderers/renderer.h"

#include <glm/glm.hpp>

namespace engine
{
    class Renderer;
    
    class UIBase : private NonCopyable
    {
    public:
        UIBase();
        virtual ~UIBase();

        bool isEnabled() const { return m_isEnabled; }
        void setEnabled(bool enabled) { m_isEnabled = enabled; }

        virtual void clean() = 0;

    protected:
        bool m_isEnabled{ true };
        GLFWwindow* m_window{};
        
        unsigned int m_VAO{}, m_VBO{}; // TO REMOVE !!!!!!!!!!!!!!!!!!!!!!!!!!


        Renderer* m_renderer{};
    };
}