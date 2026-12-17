#pragma once

#include "../../common_defines.h"

namespace engine
{
    /// <summary>
    /// OpenGL render state helper
    /// </summary>
    class OpenGLHelper final
    {
    public:

        // Face Culling
        static void enableFaceCulling();
        static void disableFaceCulling();
        static void setCullFace(GLenum mode);
        static bool isFaceCullingEnabled();

        // Depth Testing
        static void enableDepthTest();
        static void disableDepthTest();
        static void setDepthFunc(GLenum func);
        static void setDepthWrite(bool enabled);

        // Depth Mask
        static void enableDepthMask();
        static void disableDepthMask();

        // Stencil
        static void enableStencilTest();
        static void disableStencilTest();

        // Stencil Mask
        static void enableStencilWrite();
        static void disableStencilWrite();

        static void setStencilFunc(GLenum func, GLint ref, GLuint mask);


        // Blending
        static void enableBlending();
        static void disableBlending();
        static void setBlendFunc(GLenum srcFactor, GLenum dstFactor);

        // Wireframe / Fill
        static void enableWireframe();
        static void disableWireframe();
        static void setPolygonMode(GLint value);
        static void enableDepthBiasingForFilledPolygons();
        static void disableDepthBiasingForFilledPolygons();
        static void setPolygonOffset(float x, float y);

        // Front Face
        static void setFrontFace(GLenum winding);

        // Common presets
        static void setOpaque();
        static void setTransparent();

        // Blend modes
        static void blend();

        // Cubemap
        static void enableCubeMapSeamless();
        static void disableCubeMapSeamless();

        // Debug
        static void enableDebugOutput();
        static void disableDebugOutput();
    };
}