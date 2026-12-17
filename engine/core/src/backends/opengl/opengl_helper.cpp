#include "../../../include/backends/opengl/opengl_helper.h"

namespace engine
{
    //--------------------------------------------------------------------------
    // Face Culling
    //--------------------------------------------------------------------------

    void OpenGLHelper::enableFaceCulling()
    {
        glEnable(GL_CULL_FACE);
    }

    void OpenGLHelper::disableFaceCulling()
    {
        glDisable(GL_CULL_FACE);
    }

    void OpenGLHelper::setCullFace(GLenum mode)
    {
        glCullFace(mode);
    }

    bool OpenGLHelper::isFaceCullingEnabled()
    {
        GLboolean cullingEnabled = glIsEnabled(GL_CULL_FACE);
        return static_cast<bool>(cullingEnabled);
    }

    //--------------------------------------------------------------------------
    // Depth Testing
    //--------------------------------------------------------------------------

    void OpenGLHelper::enableDepthTest()
    {
        glEnable(GL_DEPTH_TEST);
    }

    void OpenGLHelper::disableDepthTest()
    {
        glDisable(GL_DEPTH_TEST);
    }

    void OpenGLHelper::setDepthFunc(GLenum func)
    {
        glDepthFunc(func);
    }

    void OpenGLHelper::setDepthWrite(bool enabled)
    {
        glDepthMask(enabled ? GL_TRUE : GL_FALSE);
    }

    //--------------------------------------------------------------------------
    // Depth Mask
    //--------------------------------------------------------------------------

    void OpenGLHelper::enableDepthMask()
    {
        glDepthMask(GL_TRUE);
    }
    
    void OpenGLHelper::disableDepthMask()
    {
        glDepthMask(GL_FALSE);
    }

    //--------------------------------------------------------------------------
    // Stencil
    //--------------------------------------------------------------------------

    void OpenGLHelper::enableStencilTest()
    {
        glEnable(GL_STENCIL_TEST);
    }

    void OpenGLHelper::disableStencilTest()
    {
        glDisable(GL_STENCIL_TEST);
    }

    // Stencil Mask
    void OpenGLHelper::enableStencilWrite()
    {
        glStencilMask(0xFF);
    }

    void OpenGLHelper::disableStencilWrite()
    {
        glStencilMask(0x00);
    }

    void OpenGLHelper::setStencilFunc(GLenum func, GLint ref, GLuint mask)
    {
        glStencilFunc(func, ref, mask);
    }

    //--------------------------------------------------------------------------
    // Blending
    //--------------------------------------------------------------------------

    void OpenGLHelper::enableBlending()
    {
        glEnable(GL_BLEND);
    }

    void OpenGLHelper::disableBlending()
    {
        glDisable(GL_BLEND);
    }

    void OpenGLHelper::setBlendFunc(GLenum srcFactor, GLenum dstFactor)
    {
        glBlendFunc(srcFactor, dstFactor);
    }

    //--------------------------------------------------------------------------
    // Polygon Mode
    //--------------------------------------------------------------------------

    void OpenGLHelper::enableWireframe()
    {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }

    void OpenGLHelper::disableWireframe()
    {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }

    void OpenGLHelper::setPolygonMode(GLint value)
    {
        glPolygonMode(GL_FRONT_AND_BACK, value);
    }

    void OpenGLHelper::enableDepthBiasingForFilledPolygons()
    {
        glEnable(GL_POLYGON_OFFSET_FILL);
    }

    void OpenGLHelper::disableDepthBiasingForFilledPolygons()
    {
        glDisable(GL_POLYGON_OFFSET_FILL);
    }

    void OpenGLHelper::setPolygonOffset(float x, float y)
    {
        glPolygonOffset(x, y);
    }
    
    //--------------------------------------------------------------------------
    // Front Face
    //--------------------------------------------------------------------------

    void OpenGLHelper::setFrontFace(GLenum winding)
    {
        glFrontFace(winding);
    }

    //--------------------------------------------------------------------------
    // Presets
    //--------------------------------------------------------------------------

    void OpenGLHelper::setOpaque()
    {
        glDisable(GL_BLEND);
        glDepthMask(GL_TRUE);
    }

    void OpenGLHelper::setTransparent()
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
    }

    //--------------------------------------------------------------------------
    // Blend modes
    //--------------------------------------------------------------------------

    void OpenGLHelper::blend()
    {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    //--------------------------------------------------------------------------
    // Cubemap
    //--------------------------------------------------------------------------

    void OpenGLHelper::enableCubeMapSeamless()
    {
        glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
    }

    void OpenGLHelper::disableCubeMapSeamless()
    {
        glDisable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
    }

    //--------------------------------------------------------------------------
    // Debug
    //--------------------------------------------------------------------------

    void OpenGLHelper::enableDebugOutput()
    {
        glEnable(GL_DEBUG_OUTPUT);
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    }

    void OpenGLHelper::disableDebugOutput()
    {
        glDisable(GL_DEBUG_OUTPUT);
        glDisable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    }
}