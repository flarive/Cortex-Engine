#include "../../include/renderers/opengl_renderer.h"

#include <memory>
#include <cstddef>

engine::OpenGLRenderer::OpenGLRenderer(GLFWwindow* window, RenderMethod method)
    : Renderer(window, method)
{
    logger.trace("OpenGLRenderer base constructor called");
}

void engine::OpenGLRenderer::loadShaders()
{
    // color framebuffer to screen shader
    screenShader = std::make_unique<OpenGLShader>("screen");
    screenShader->init("shaders/framebuffers_screen.vert", "shaders/framebuffers_screen.frag");

    // for spot lights or directional lights
    directionalDepthMapShader = std::make_unique<OpenGLShader>("simpleDepthBuffer1");
    directionalDepthMapShader->init("shaders/shadow_mapping_depth.vert", "shaders/shadow_mapping_depth.frag");

    directionalDepthMapTessellationShader = std::make_unique<OpenGLShader>("simpleDepthBuffer1Tess");
    directionalDepthMapTessellationShader->init("shaders/shadow_mapping_depth_tess.vert", "shaders/shadow_mapping_depth_tess.tcs", "shaders/shadow_mapping_depth_tess.tes", nullptr, "shaders/shadow_mapping_depth_tess.frag");

    // for point lights
    pointDepthMapShader = std::make_unique<OpenGLShader>("simpleDepthBuffer2");
    pointDepthMapShader->init("shaders/point_shadow_depth.vert", "shaders/point_shadow_depth.geom", "shaders/point_shadow_depth.frag");

    pointDepthMapTessellationShader = std::make_unique<OpenGLShader>("simpleDepthBuffer2Tess");
    pointDepthMapTessellationShader->init("shaders/point_shadow_depth.vert", "shaders/point_shadow_depth.geom", "shaders/point_shadow_depth.frag");

    // debug only
    depthMapToQuadShader = std::make_unique<OpenGLShader>("debugDepthQuad");
    depthMapToQuadShader->init("shaders/debug/debug_quad_depth.vert", "shaders/debug/debug_quad_depth.frag");

    cubeFaceDebugShader = std::make_unique<OpenGLShader>("debugDepthCube");
    cubeFaceDebugShader->init("shaders/debug/cube_face_debugger.vert", "shaders/debug/cube_face_debugger.frag");

    // Editor mode outline shader
    m_outlineColorShader = std::make_unique<OpenGLShader>("outline");
    m_outlineColorShader->init("shaders/debug/stencil_testing.vert", "shaders/debug/stencil_testing.frag");

    // Post process bloom shaders
    m_bloomBrightExtractionShader = std::make_unique<OpenGLShader>("brightExtraction");
    m_bloomBrightExtractionShader->init("shaders/postfx/bloom_bright_extraction.vert", "shaders/postfx/bloom_bright_extraction.frag");

    m_bloomBlurShader = std::make_unique<OpenGLShader>("bloomBlur");
    m_bloomBlurShader->init("shaders/postfx/bloom_blur.vert", "shaders/postfx/bloom_blur.frag");

    m_bloomFinalShader = std::make_unique<OpenGLShader>("bloomFinal");
    m_bloomFinalShader->init("shaders/postfx/bloom_combine_final.vert", "shaders/postfx/bloom_combine_final.frag");


    // UI
    uiTextShader = std::make_unique<OpenGLShader>("UITextShader");
    uiTextShader->init("shaders/ui/text.vert", "shaders/ui/text.frag");

    uiRectShader = std::make_unique<OpenGLShader>("UIRectShader");
    uiRectShader->init("shaders/ui/rectangle.vert", "shaders/ui/rectangle.frag");

    uiSpriteShader = std::make_unique<OpenGLShader>("UISpriteShader");
    uiSpriteShader->init("shaders/ui/sprite.vert", "shaders/ui/sprite.frag");
    

    Renderer::loadShaders();




    // ?????????????
    m_spriteGPUResource = uploadUISprite();
    if (!m_spriteGPUResource)
    {
        logger.error("OpenGLRenderer: failed to initialize sprite geometry");
    }

}

bool engine::OpenGLRenderer::bindShaderTextures(std::unique_ptr<Shader>& shader, const std::vector<std::shared_ptr<Texture>>& textures, const std::string& meshName, int baseUnit, bool resetHasTextures)
{
    static int m_maxFragUnits{};

    // Query once per program startup and cache these caps, not every bind
    if (m_maxFragUnits == 0)
    {
        GLint maxFragUnits = 16;
        glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &maxFragUnits);
        m_maxFragUnits = maxFragUnits;
    }

    // Use shader once for the whole material
    shader->use();

    int unit = baseUnit;
    bool success = true;

    if (resetHasTextures)
    {
        // cleanup any previous bindings for this shader's material uniforms
        if (shader->getShaderType() == ShaderType::PBR || shader->getShaderType() == ShaderType::PBRTessellation)
        {
            shader->setBool("material.has_texture_diffuse_map", false);
            shader->setBool("material.has_texture_normal_map", false);
            shader->setBool("material.has_texture_metalness_map", false);
            shader->setBool("material.has_texture_roughness_map", false);
            shader->setBool("material.has_texture_ao_map", false);
            shader->setBool("materialHeight.has_texture_height_map", false);
            shader->setBool("material.has_texture_emissive_map", false);
            shader->setBool("material.has_texture_opacity_map", false);

            shader->setBool("material.has_texture_arm_map", false);
            shader->setBool("material.has_texture_rm_map", false);
        }
        else
        {
            shader->setBool("material.has_texture_diffuse_map", false);
            shader->setBool("material.has_texture_specular_map", false);
            shader->setBool("material.has_texture_normal_map", false);
            shader->setBool("materialHeight.has_texture_height_map", false);
            shader->setBool("material.has_texture_emissive_map", false);
            shader->setBool("material.has_texture_opacity_map", false);
        }
    }

    // No textures to bind (not loaded yet may be ?)
    if (textures.empty())
        return true;


    for (const auto& tex : textures)
    {
        const std::string_view uniformSamplerName = getUniformSamplerName(tex->getType());

        std::string uniformName = std::format("material.{}", uniformSamplerName);
        std::string hasMapName = std::format("material.has_{}_map", uniformSamplerName);

        if (tex->needsUpload())
        {
            // texture not uploaded yet to the GPU, upload it lazy
            tex->setGPUResource(uploadTexture(tex->getTextureData()));
        }

        if (tex->getType() == TextureSlot::Height)
        {
            uniformName = std::format("materialHeight.{}", uniformSamplerName);
            hasMapName = std::format("materialHeight.has_{}_map", uniformSamplerName);
        }

        auto gpuResource = tex->getGPUResource();
        if (!gpuResource)
        {
            logger.error("Texture '{}' has no GPU resource", tex->getPath());
            return false;
        }

        auto resource = std::static_pointer_cast<OpenGLTextureGPUResource>(gpuResource);
        if (!resource)
        {
            logger.error("Texture '{}' GPU resource is not OpenGLTextureGPUResource", tex->getPath());
            return false;
        }

        // If no texture, mark false and continue (don’t change unit).
        if (resource->getTextureID() == 0)
        {
            shader->setBool(hasMapName, false);
            continue;
        }

        // Ensure we have room on the device
        if (unit >= m_maxFragUnits)
        {
            logger.error("Texture unit {} exceeds GL_MAX_TEXTURE_IMAGE_UNITS={} for uniform {}", unit, m_maxFragUnits, uniformName);
            shader->setBool(hasMapName, false);
            success = false;
            break; // or return false;
        }

        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, resource->getTextureID());

        //logger.info("Bind mesh {} texture id {} '{}' type {} to unit {}", meshName, resource->textureID, tex->getPath(), static_cast<int>(tex->getType()), unit);

#ifdef DEBUG
        // Keep this in debug only; glGetError is expensive
        if (GLenum error = glGetError(); error != GL_NO_ERROR)
        {
            logger.error("Bind mesh GL error 0x{:X} binding '{}' to unit {} (target={})", error, uniformSamplerName, unit, target);
            shader->setBool(hasMapName, false);
            success = false;
            // Continue to bind others, or break if you prefer fail-fast.
            ++unit;
            continue;
        }
#endif

        // Assign the sampler to the unit and flag presence
        shader->setInt(uniformName, unit);
        shader->setBool(hasMapName, true);

        //logger.info("Setting {} = true", hasMapName);
        //logger.info("Setting {} = {}", uniformName, unit);

        ++unit;
    }

    // No need to reset glActiveTexture here.
    return success;
}

void engine::OpenGLRenderer::unbindShaderTextures(const std::vector<std::shared_ptr<Texture>>& textures, int baseUnit) const
{
    unsigned int unit = baseUnit;
    for (const auto& tex : textures)
    {
        std::shared_ptr<OpenGLTextureGPUResource> resource = std::static_pointer_cast<OpenGLTextureGPUResource>(tex->getGPUResource());
        if (!resource)
            return;

        if (resource->getTextureID() == 0)
            continue;

        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D /* or tex.target */, 0);
        ++unit;
    }
    // No need to set back to GL_TEXTURE0
}

std::string_view engine::OpenGLRenderer::getUniformSamplerName(TextureSlot slot) const
{
    switch (slot)
    {
        case TextureSlot::Diffuse:  return "texture_diffuse";
        case TextureSlot::Specular: return "texture_specular";
        case TextureSlot::Normal:   return "texture_normal";
        case TextureSlot::Metallic: return "texture_metalness";
        case TextureSlot::Roughness:return "texture_roughness";
        case TextureSlot::AO:       return "texture_ao";
        case TextureSlot::Height:   return "texture_height";
        case TextureSlot::Emissive: return "texture_emissive";
        case TextureSlot::Opacity:  return "texture_opacity";
        case TextureSlot::ARM:      return "texture_arm";
        case TextureSlot::RM:       return "texture_rm";
    }

    return "texture_diffuse";
}

void engine::OpenGLRenderer::renderModel(Model& model, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix, const Transform& localTransform, SharedModel* sharedModel)
{
    ShaderType type = shader->getShaderType();

    model.setTransform(localTransform.getLocalPosition(), localTransform.getLocalRotation(), localTransform.getLocalScale());

    shader->use();

    if (type == ShaderType::BlinnPhong || type == ShaderType::PBR || type == ShaderType::DepthBufferDirectionalLights || type == ShaderType::DepthBufferPointLights)
    {
        shader->setBool("isAnimated", model.hasBones());
    }

    if (type == ShaderType::BlinnPhong || type == ShaderType::PBR)
    {
        shader->setBool("isTessellated", false);
    }

    if (!sharedModel)
    {
        for (auto& mesh : model.getMeshes()) {
            renderMesh(*mesh, shader, transformMatrix);
        }
    }
    else
    {
        // shared model, loaded one time, drawn multiple times
        for (auto& mesh : sharedModel->getMeshes()) {
            renderMesh(*mesh, shader, transformMatrix);
        }
    }
}

void engine::OpenGLRenderer::renderMesh(Mesh& mesh, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix)
{
    ShaderType type = shader->getShaderType();

    auto material = mesh.getMaterial();
    if (!material)
        return;

    if (!material || !shader->isValid()) {
        logger.error("Material or shader not valid. Skipping draw");
        return;
    }

    if (!material->areAllTexturesLoaded()) {
        logger.error("Textures not ready. Deferring draw");
        return;
    }

    // Lazy GPU upload
    if (!mesh.getGPUResource())
    {
        uploadMesh(mesh);
    }

    auto resource = std::static_pointer_cast<OpenGLMeshGPUResource>(mesh.getGPUResource());
    if (!resource) {
        logger.error("Mesh GPU resource missing. Skipping draw");
        return;
    }

    shader->use();
    OpenGLDebug::checkGLError("shader.use.mesh");

    if (material)
    {
        if (type == ShaderType::BlinnPhong || type == ShaderType::PBR)
        {
            if (!bindShaderTextures(shader, material->getTextures(), mesh.getName(), Material::MATERIAL_BASE_UNIT)) {
                logger.error("Failed to bind textures. Skipping draw");
                return;
            }

            mesh.handleOpacity(shader);
            setShaderCommonUniforms(shader, material, type);

            // ???????????????????
            /*shader->setBool("material.canCastShadows", mesh->canCastShadows());
            shader->setBool("material.canReceiveShadows", mesh->canReceiveShadows());*/
        }


        // used by all shaders (blinnphong, pbr, simpleDepthBuffer1, simpleDepthBuffer2)
        glm::mat4 finalTransform = transformMatrix;

        

        if (!mesh.isSkinned())
            finalTransform *= mesh.getNodeTransform();

        shader->setMat4("model", finalTransform);

        if (type == ShaderType::BlinnPhong || type == ShaderType::PBR)
        {
            shader->setMat3("normalMatrix", glm::transpose(glm::inverse(glm::mat3(finalTransform))));
            shader->setBool("hasTangents", mesh.hasTangents()); // depends on loaded model and model format
        }

        // Send to GPU
        glBindVertexArray(resource->vao);
        OpenGLDebug::checkGLError("glBindVertexArray.mesh");


        bool wasFaceCullingEnabled = OpenGLHelper::isFaceCullingEnabled();

        // disable face culling for transparent primitives (to see back faces)
        if (type == ShaderType::PBR)
        {
            if (material->isTransparent() || material->hasTransmission())
                OpenGLHelper::disableFaceCulling();
        }

        glDrawElements(GL_TRIANGLES, mesh.getIndexCount(), GL_UNSIGNED_INT, 0);
        OpenGLDebug::checkGLError("glDrawArrays.mesh");

        // re enable face culling for transparent primitives if face culling was enabled
        if (wasFaceCullingEnabled)
            OpenGLHelper::enableFaceCulling();
        else
            OpenGLHelper::disableFaceCulling();

        glBindVertexArray(0);
        OpenGLDebug::checkGLError("glBindVertexArray.mesh");

        // draw normals for debug
        //SceneSettings& sceneSettings = engine::Singleton::getInstance()->sceneSettings();

        //if (sceneSettings.drawNormalsVisualHelpers) {
        //    drawDebugNormals(projection, view, transformMatrix);
        //}

        if (type == ShaderType::BlinnPhong || type == ShaderType::PBR)
        {
            unbindShaderTextures(material->getTextures()); // Unbind textures to prevent OpenGL state retention
            OpenGLDebug::checkGLError("Unbind.mesh");
        }

        // restore opacity defaults
        OpenGLHelper::setOpaque();
    }
}

void engine::OpenGLRenderer::renderPrimitive(Primitive& primitive, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix, const Transform& localTransform)
{
    ShaderType type = shader->getShaderType();

    auto material = primitive.getMaterial();
    if (!material)
        return;

    if (!material || !shader->isValid()) {
        logger.error("Material or shader not valid. Skipping draw");
        return;
    }

    if (!material->areAllTexturesLoaded()) {
        logger.error("Textures not ready. Deferring draw");
        return;
    }

    // Lazy GPU upload
    if (!primitive.getGPUResource())
    {
        uploadPrimitive(primitive);
    }

    auto resource = std::static_pointer_cast<OpenGLMeshGPUResource>(primitive.getGPUResource());
    if (!resource) {
        logger.error("Primitive GPU resource missing. Skipping draw");
        return;
    }

    shader->use();
    OpenGLDebug::checkGLError("shader.use.primitive");

    primitive.setTransform(localTransform.getLocalPosition(), localTransform.getLocalRotation(), localTransform.getLocalScale());

    if (material)
    {
        if (type == ShaderType::BlinnPhong || type == ShaderType::PBR)
        {
            if (!bindShaderTextures(shader, material->getTextures(), Primitive::primitiveTypeToString(primitive.getTypeID()), Material::MATERIAL_BASE_UNIT)) {
                logger.error("Failed to bind textures. Skipping draw");
                return;
            }

            primitive.handleOpacity(shader);
            setShaderCommonUniforms(shader, material, type);

            shader->setBool("material.canCastShadows", primitive.canCastShadows());
            shader->setBool("material.canReceiveShadows", primitive.canReceiveShadows());
        }
    }
    
    // used by all shaders (blinnphong, pbr, simpleDepthBuffer1, simpleDepthBuffer2)
    if (type != ShaderType::Phong)
    {
        // old way not using UBOs
        shader->setMat4("model", transformMatrix);
    }
    else
    {
        // new OpenGL/Vulkan shared way using UBOS
        PhongModelUBO phongModelUBO{ transformMatrix };
        shader->updateUniformBuffer("PhongModelUBO", &phongModelUBO, sizeof(PhongModelUBO));
    }


    if (type == ShaderType::BlinnPhong || type == ShaderType::PBR)
    {
        shader->setMat3("normalMatrix", glm::transpose(glm::inverse(glm::mat3(transformMatrix))));
        shader->setBool("hasTangents", true);
        shader->setBool("isAnimated", false);
        shader->setBool("isTessellated", primitive.isTessellated());
    }

    // Send to GPU
    glBindVertexArray(resource->vao);
    OpenGLDebug::checkGLError("glBindVertexArray.primitive");

    bool wasFaceCullingEnabled = OpenGLHelper::isFaceCullingEnabled();

    // disable face culling for transparent primitives (to see back faces)
    if (material->isTransparent() || material->hasTransmission())
        OpenGLHelper::disableFaceCulling();

    if (primitive.getTypeID() == PrimitiveType::triangle)
    {
        glDrawArrays(GL_TRIANGLES, 0, 3);
    }
    else if (primitive.getTypeID() == PrimitiveType::plane || primitive.getTypeID() == PrimitiveType::billboard)
    {
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }
    else if (primitive.getTypeID() == PrimitiveType::cube)
    {
        glDrawArrays(GL_TRIANGLES, 0, 36);
    }
    else if (primitive.getTypeID() == PrimitiveType::sphere || primitive.getTypeID() == PrimitiveType::cone || primitive.getTypeID() == PrimitiveType::cylinder)
    {
        glDrawElements(GL_TRIANGLE_STRIP, primitive.getIndexCount(), GL_UNSIGNED_INT, 0);
    }

    OpenGLDebug::checkGLError("glDrawElements.primitive");

    // re enable face culling for transparent primitives if face culling was enabled
    if (wasFaceCullingEnabled)
        OpenGLHelper::enableFaceCulling();
    else
        OpenGLHelper::disableFaceCulling();

    glBindVertexArray(0);
    OpenGLDebug::checkGLError("glBindVertexArray.primitive");

    if (material && (type == ShaderType::BlinnPhong || type == ShaderType::PBR))
    {
        unbindShaderTextures(material->getTextures()); // Unbind textures to prevent OpenGL state retention
        OpenGLDebug::checkGLError("Unbind.primitive");
    }

    // restore opacity defaults
    OpenGLHelper::setOpaque();
}

void engine::OpenGLRenderer::renderParticleSystem(ParticleSystem& primitive, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix, const Transform& localTransform, const glm::mat4& projection, const glm::mat4& view)
{
    ShaderType type = shader->getShaderType();

    auto material = primitive.getMaterial();
    if (!material)
        return;

    if (type != ShaderType::BlinnPhong && type != ShaderType::PBR) {
        return;
    }

    if (!material || !shader->isValid()) {
        logger.error("Material or shader not valid. Skipping draw");
        return;
    }

    if (!material->areAllTexturesLoaded()) {
        logger.error("Textures not ready. Deferring draw");
        return;
    }

    // Lazy GPU upload
    if (!primitive.getGPUResource())
    {
        uploadParticleSystem(primitive);
    }

    auto resource = std::static_pointer_cast<OpenGLParticleGPUResource>(primitive.getGPUResource());
    if (!resource) {
        logger.error("ParticleSystem GPU resource missing.Skipping draw");
        return;
    }
    
    auto particleSystemType = primitive.getParticleSystemType();

    primitive.generateRenderData();

    const auto& renderData = primitive.getRenderData();
    updateParticleSystemBuffers(primitive, renderData);


    primitive.setTransform(localTransform.getLocalPosition(), localTransform.getLocalRotation(), localTransform.getLocalScale());

    if (particleSystemType == ParticleSystemType::basic)
    {
        // Particle quads are instanciated (spawn) on CPU side
        auto& shaderSourceBasic = primitive.getShaderSourceBasic();
        
        if (!bindShaderTextures(shaderSourceBasic, material->getTextures(), "", Material::MATERIAL_BASE_UNIT, false)) {
            logger.error("Failed to bind textures. Skipping draw");
            return;
        }

        shaderSourceBasic->use();
        shaderSourceBasic->setMat4("model", transformMatrix);
        shaderSourceBasic->setMat4("view", view);
        shaderSourceBasic->setMat4("projection", projection);
    }
    else if (particleSystemType == ParticleSystemType::geometry)
    {
        // Particle quads are instanciated (spawn) on GPU side
        auto& shaderSourceGeometry = primitive.getShaderSourceGeometry();

        if (!bindShaderTextures(shaderSourceGeometry, material->getTextures(), "", Material::MATERIAL_BASE_UNIT, false)) {
            logger.error("Failed to bind textures. Skipping draw");
            return;
        }

        shaderSourceGeometry->use();
        shaderSourceGeometry->setMat4("model", transformMatrix);
        shaderSourceGeometry->setMat4("view", view);
        shaderSourceGeometry->setMat4("projection", projection);
        shaderSourceGeometry->setFloat("squareSize", primitive.getSquareSize());
    }
    else if (particleSystemType == ParticleSystemType::instanced)
    {
        auto& shaderSourceInstance = primitive.getShaderSourceInstanced();

        if (!bindShaderTextures(shaderSourceInstance, material->getTextures(), "", Material::MATERIAL_BASE_UNIT, false)) {
            logger.error("Failed to bind textures. Skipping draw");
            return;
        }

        shaderSourceInstance->use();
        shaderSourceInstance->setMat4("model", transformMatrix);
        shaderSourceInstance->setMat4("view", view);
        shaderSourceInstance->setMat4("projection", projection);
    }

    OpenGLHelper::disableDepthMask();
    OpenGLHelper::enableBlending();
    OpenGLHelper::setBlendFunc(GL_SRC_ALPHA, GL_ONE);


    if (particleSystemType == ParticleSystemType::basic)
    {
        // Send to GPU
        glBindVertexArray(resource->vao);
        OpenGLDebug::checkGLError("glBindVertexArray");

        // Give quads list pre generated on CPU side
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(renderData.indices.size()), GL_UNSIGNED_INT, nullptr);
        OpenGLDebug::checkGLError("glDrawElements");

        primitive.incrementDrawCalls(); // Increment for each draw call
    }
    else if (particleSystemType == ParticleSystemType::geometry)
    {
        // Send to GPU
        glBindVertexArray(resource->vao);
        OpenGLDebug::checkGLError("glBindVertexArray");

        // Just giving particle positions and the according quads will be generated by geometry shader on GPU side
        glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(renderData.centerPoints.size()));
        OpenGLDebug::checkGLError("glDrawArrays");

        primitive.incrementDrawCalls(); // Increment for each draw call
    }
    else if (particleSystemType == ParticleSystemType::instanced)
    {
        // Send to GPU
        auto gpu = std::static_pointer_cast<OpenGLParticleGPUResource>(primitive.getGPUResource());
        glBindVertexArray(gpu->vao);
        OpenGLDebug::checkGLError("glBindVertexArray");

        glDrawArraysInstanced(GL_TRIANGLES, 0, 6, static_cast<GLsizei>(renderData.instancePositions.size()));
        OpenGLDebug::checkGLError("glDrawArraysInstanced");

        primitive.incrementDrawCalls(); // Increment for each draw call
    }

    glBindVertexArray(0);
    OpenGLDebug::checkGLError("glBindVertexArray");

    unbindShaderTextures(material->getTextures()); // Unbind textures to prevent OpenGL state retention
    OpenGLDebug::checkGLError("Unbind");

    OpenGLHelper::setDepthWrite(true);
}

void engine::OpenGLRenderer::renderTerrain(Terrain& primitive, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix, const Transform& localTransform)
{
    ShaderType type = shader->getShaderType();

    auto material = primitive.getMaterial();
    if (!material)
        return;

    if (!material || !shader->isValid()) {
        logger.error("Material or shader not valid. Skipping draw");
        return;
    }

    if (!material->areAllTexturesLoaded()) {
        logger.error("Textures not ready. Deferring draw");
        return;
    }

    // CPU geometry not ready
    if (primitive.getRenderData().vertices.empty())
        return;

    // Lazy GPU upload
    if (!primitive.getGPUResource())
    {
        uploadTerrain(primitive);
    }

    auto resource = std::static_pointer_cast<OpenGLTerrainGPUResource>(primitive.getGPUResource());
    if (!resource) {
        logger.error("Terrain GPU resource missing. Skipping draw");
        return;
    }

    shader->use();
    OpenGLDebug::checkGLError("shader.use.terrain");

    primitive.setTransform(localTransform.getLocalPosition(), localTransform.getLocalRotation(), localTransform.getLocalScale());

    if (type == ShaderType::BlinnPhongTessellation || type == ShaderType::PBRTessellation)
    {
        if (!bindShaderTextures(shader, material->getTextures(), "", Material::MATERIAL_BASE_UNIT)) {
            logger.error("Failed to bind textures. Skipping draw");
            return;
        }

        setShaderCommonUniforms(shader, material, type);

        shader->setBool("material.canCastShadows", primitive.canCastShadows());
        shader->setBool("material.canReceiveShadows", primitive.canReceiveShadows());
    }
    else if (type == ShaderType::DepthBufferDirectionalLightsTessellation)
    {
        std::shared_ptr<Texture> heightTexture = material->getHeightTexture();

        auto heightTextureResource = std::static_pointer_cast<OpenGLTextureGPUResource>(heightTexture->getGPUResource());
        if (!heightTextureResource)
            return;


        if (heightTexture && heightTextureResource->getTextureID() > 0)
        {
            shader->setInt("materialHeight.texture_height", heightTextureResource->getTextureID());
            shader->setBool("materialHeight.has_texture_height_map", true);
        }
        else
        {
            shader->setInt("materialHeight.texture_height", 0);
            shader->setBool("materialHeight.has_texture_height_map", false);
        }
    }

    shader->setMat4("model", transformMatrix);

    if (type == ShaderType::BlinnPhongTessellation || type == ShaderType::PBRTessellation)
    {
        shader->setBool("hasTangents", true);
        shader->setBool("isAnimated", false);
        shader->setBool("isTessellated", primitive.isTessellated());
    }

    if (type == ShaderType::BlinnPhongTessellation || type == ShaderType::PBRTessellation || type == ShaderType::DepthBufferDirectionalLightsTessellation)
    {
        shader->setFloat("heightFactor", primitive.getHeightFactor());
        shader->setVec2("heightOffset", primitive.getHeightOffset());

        if (type == ShaderType::BlinnPhongTessellation || type == ShaderType::PBRTessellation)
        {
            shader->setFloat("heightTextureSize", static_cast<float>(primitive.getTextureWidth()));
        }
    }

    // Render terrain
    glBindVertexArray(resource->vao);
    OpenGLDebug::checkGLError("glBindVertexArray.terrain");

    // Configure tessellation patches
    glPatchParameteri(GL_PATCH_VERTICES, TERRAIN_TESSELLATION_PATCH_COUNT);
    OpenGLDebug::checkGLError("glPatchParameteri.terrain");

    // Draw terrain
    glDrawArrays(GL_PATCHES, 0, static_cast<GLsizei>(primitive.getVerticeCount()));
    OpenGLDebug::checkGLError("glDrawArrays.terrain");

    glBindVertexArray(0);


    if (type == ShaderType::BlinnPhongTessellation || type == ShaderType::PBRTessellation)
    {
        unbindShaderTextures(material->getTextures()); // Unbind textures to prevent OpenGL state retention
        OpenGLDebug::checkGLError("Unbind.terrain");
    }
}

void engine::OpenGLRenderer::setShaderCommonUniforms(std::unique_ptr<Shader>& shader, std::shared_ptr<Material>& material, ShaderType type)
{
    std::shared_ptr<BlinnPhongMaterial> blinnPhongMaterial{};
    std::shared_ptr<PBRMaterial> pbrMaterial{};

    if (material->getTypeID() == MaterialType::PBR)
        pbrMaterial = std::static_pointer_cast<PBRMaterial>(material);
    else
        blinnPhongMaterial = std::static_pointer_cast<BlinnPhongMaterial>(material);

    if (type == ShaderType::PBR || type == ShaderType::PBRTessellation)
    {
        shader->setVec3("material.baseColorFactor", pbrMaterial->getBaseColorFactor());
        shader->setFloat("material.roughnessMapIntensity", pbrMaterial->getRougnessIntensity());
        shader->setFloat("material.metallicMapIntensity", pbrMaterial->getMetallicIntensity());
        shader->setFloat("material.ambientOcclusionMapIntensity", pbrMaterial->getAmbientOcclusionIntensity());

        shader->setFloat("material.IOR", pbrMaterial->getIOR());
        shader->setFloat("material.transmission", pbrMaterial->getTransmission());
        shader->setFloat("material.thickness", pbrMaterial->getThickness());
        shader->setVec3("material.attenuationColor", pbrMaterial->getAttenuationColor());
        shader->setFloat("material.attenuationDistance", pbrMaterial->getAttenuationDistance());
    }
    else  if (type == ShaderType::BlinnPhong || type == ShaderType::BlinnPhongTessellation)
    {
        shader->setFloat("material.specularMapIntensity", blinnPhongMaterial->getSpecularIntensity());
        shader->setFloat("material.shininess", blinnPhongMaterial->getShininessIntensity());
        shader->setVec3("material.ambient_color", blinnPhongMaterial->getAmbientColor());
        shader->setVec3("material.diffuse_color", blinnPhongMaterial->getDiffuseColor());
        shader->setVec3("material.specular_color", blinnPhongMaterial->getSpecularColor());
    }

    shader->setBool("material.useParallaxMapping", material->useParallaxMapping());
    shader->setFloat("material.parallaxMapIntensity", material->getParallaxIntensity());

    shader->setFloat("material.normalMapIntensity", material->getNormalIntensity());
    shader->setFloat("material.emissiveStrength", material->getEmissiveStrength());
    shader->setVec3("material.emissiveColor", material->getEmissiveColorFactor());

    shader->setFloat("material.opacity", material->getOpacityIntensity());
}

void engine::OpenGLRenderer::uploadMesh(Mesh& mesh)
{
    auto resource = std::make_shared<OpenGLMeshGPUResource>();

    glGenVertexArrays(1, &resource->vao);
    glGenBuffers(1, &resource->vbo);
    glGenBuffers(1, &resource->ebo);

    glBindVertexArray(resource->vao);

    glBindBuffer(GL_ARRAY_BUFFER, resource->vbo);
    glBufferData(GL_ARRAY_BUFFER, mesh.getVertices().size() * sizeof(Vertex), mesh.getVertices().data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, resource->ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh.getIndices().size() * sizeof(unsigned int), mesh.getIndices().data(), GL_STATIC_DRAW);

    setupVertexLayout(true, true);

    glBindVertexArray(0);

    mesh.setGPUResource(resource);

    // TODO call mesh->setGPUResource(nullptr); to destroy the resource when mesh is unloaded
}

void engine::OpenGLRenderer::uploadPrimitive(Primitive& primitive)
{
    auto resource = std::make_shared<OpenGLMeshGPUResource>();

    glGenVertexArrays(1, &resource->vao);
    glGenBuffers(1, &resource->vbo);
    glGenBuffers(1, &resource->ebo);

    glBindVertexArray(resource->vao);

    const PrimitiveRenderData& renderData = primitive.getRenderData(); // Ensure render data is generated before uploading

    glBindBuffer(GL_ARRAY_BUFFER, resource->vbo);
    glBufferData(GL_ARRAY_BUFFER, renderData.vertices.size() * sizeof(Vertex), renderData.vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, resource->ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, renderData.indices.size() * sizeof(unsigned int), renderData.indices.data(), GL_STATIC_DRAW);

    setupVertexLayout(true, false);

    glBindVertexArray(0);

    primitive.setGPUResource(resource);

    // TODO call mesh->setGPUResource(nullptr); to destroy the resource when mesh is unloaded
}

// Upload particle system data to GPU (one time only)
void engine::OpenGLRenderer::uploadParticleSystem(ParticleSystem& particleSystem)
{
    // Already uploaded?
    if (particleSystem.getGPUResource() != nullptr)
    {
        return;
    }

    auto gpu = std::make_shared<OpenGLParticleGPUResource>();

    // Create OpenGL resources
    glGenVertexArrays(1, &gpu->vao);
    glGenBuffers(1, &gpu->vbo);
    glGenBuffers(1, &gpu->ebo);
    glGenBuffers(1, &gpu->instanceVbo);

    glBindVertexArray(gpu->vao);

    switch (particleSystem.getParticleSystemType())
    {
    case ParticleSystemType::basic:
    {
        glBindBuffer(GL_ARRAY_BUFFER, gpu->vbo);
        setupParticleBasicLayout();
        break;
    }

    case ParticleSystemType::geometry:
    {
        glBindBuffer(GL_ARRAY_BUFFER, gpu->vbo);
        setupParticleGeometryLayout();
        break;
    }

    case ParticleSystemType::instanced:
    {
        float quadVertices[] =
        {
            // pos      // uv
            -0.5f,-0.5f, 0.0f,0.0f,
             0.5f,-0.5f, 1.0f,0.0f,
             0.5f, 0.5f, 1.0f,1.0f,

            -0.5f,-0.5f, 0.0f,0.0f,
             0.5f, 0.5f, 1.0f,1.0f,
            -0.5f, 0.5f, 0.0f,1.0f
        };

        glBindBuffer(GL_ARRAY_BUFFER, gpu->vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);

        setupParticleInstancedLayout(gpu->instanceVbo);
        break;
    }

    default:
        break;
    }

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    particleSystem.setGPUResource(gpu);
}

void engine::OpenGLRenderer::updateParticleSystemBuffers(ParticleSystem& particleSystem, const ParticleRenderData& renderData)
{
    auto gpu = std::static_pointer_cast<OpenGLParticleGPUResource>(particleSystem.getGPUResource());

    if (!gpu)
    {
        return;
    }

    glBindVertexArray(gpu->vao);

    switch (particleSystem.getParticleSystemType())
    {
    case ParticleSystemType::basic:
    {
        // Particle vertices
        glBindBuffer(GL_ARRAY_BUFFER, gpu->vbo);
        glBufferData(GL_ARRAY_BUFFER, renderData.vertices.size() * sizeof(glm::vec3), renderData.vertices.data(), GL_DYNAMIC_DRAW);

        // Particle indices
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gpu->ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, renderData.indices.size() * sizeof(unsigned int), renderData.indices.data(), GL_DYNAMIC_DRAW);
        break;
    }

    case ParticleSystemType::geometry:
    {
        // One center point per particle
        glBindBuffer(GL_ARRAY_BUFFER, gpu->vbo);
        glBufferData(GL_ARRAY_BUFFER, renderData.centerPoints.size() * sizeof(glm::vec3), renderData.centerPoints.data(), GL_DYNAMIC_DRAW);
        break;
    }

    case ParticleSystemType::instanced:
    {
        // Per-instance positions
        glBindBuffer(GL_ARRAY_BUFFER, gpu->instanceVbo);
        glBufferData(GL_ARRAY_BUFFER, renderData.instancePositions.size() * sizeof(glm::vec3), renderData.instancePositions.data(), GL_DYNAMIC_DRAW);
        break;
    }

    default:
        break;
    }

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

void engine::OpenGLRenderer::uploadTerrain(Terrain& terrain)
{
    // Already uploaded
    if (terrain.getGPUResource())
        return;

    const TerrainRenderData& renderData = terrain.getRenderData();

    // CPU geometry not ready yet
    if (renderData.vertices.empty())
        return;

    auto resource = std::make_shared<OpenGLTerrainGPUResource>();

    glGenVertexArrays(1, &resource->vao);
    glGenBuffers(1, &resource->vbo);
    glBindVertexArray(resource->vao);
    glBindBuffer(GL_ARRAY_BUFFER, resource->vbo);
    glBufferData(GL_ARRAY_BUFFER, renderData.vertices.size() * sizeof(Vertex), renderData.vertices.data(), GL_STATIC_DRAW);
    setupVertexLayout(true, false);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    terrain.setGPUResource(resource);
}

void engine::OpenGLRenderer::setupVertexLayout(bool withTangentsAndBitangents, bool withBonesAndWeights)
{
    // Position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));
    glEnableVertexAttribArray(0);

    // Normal
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
    glEnableVertexAttribArray(1);

    // Texture coordinates
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, texCoords));
    glEnableVertexAttribArray(2);

    if (withTangentsAndBitangents)
    {
        // Tangent
        glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, tangent));
        glEnableVertexAttribArray(3);

        // Bitangent
        glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, bitangent));
        glEnableVertexAttribArray(4);
    }

    if (withBonesAndWeights)
    {
        // Bones ids
        glVertexAttribIPointer(5, 4, GL_INT, sizeof(Vertex), (void*)offsetof(Vertex, boneIDs));
        glEnableVertexAttribArray(5);

        // Bones weights
        glVertexAttribPointer(6, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, weights));
        glEnableVertexAttribArray(6);
    }
}

void engine::OpenGLRenderer::setupParticleBasicLayout()
{
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 2 * sizeof(glm::vec3), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 2 * sizeof(glm::vec3), (void*)(sizeof(glm::vec3)));
    glEnableVertexAttribArray(1);
}

void engine::OpenGLRenderer::setupParticleGeometryLayout()
{
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    glEnableVertexAttribArray(0);
}

void engine::OpenGLRenderer::setupParticleInstancedLayout(GLuint instanceVBO)
{
    // Attribute 0 : quad vertex position (x,y)
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Attribute 1 : quad UV (u,v)
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Attribute 2 : per-instance particle position
    glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    glEnableVertexAttribArray(2);

    // Advance once per instance instead of per vertex
    glVertexAttribDivisor(2, 1);
}

void engine::OpenGLRenderer::uploadEditorTexture(engine::Texture& texture)
{
    if (!texture.isLoaded())
        return;
    
    // Already uploaded ?
    if (!texture.needsUpload())
        return;

    texture.setGPUResource(uploadTexture(texture.getTextureData()));
}

void engine::OpenGLRenderer::uploadMeshTextures(Mesh& mesh)
{
    if (auto material = mesh.getMaterial())
    {
        for (auto& texture : material->getTextures())
        {
            if (!texture)
                continue;

            if (!texture->isLoaded())
                continue;

            // Already uploaded ?
            if (!texture->needsUpload())
                continue;

            texture->setGPUResource(uploadTexture(texture->getTextureData()));
        }
    }
}

void engine::OpenGLRenderer::uploadPrimitiveTextures(Primitive& primitive)
{
    if (auto material = primitive.getMaterial())
    {
        for (auto& texture : material->getTextures())
        {
            if (!texture)
                continue;

            if (!texture->isLoaded())
                continue;

            // Already uploaded ?
            if (!texture->needsUpload())
                continue;

            texture->setGPUResource(uploadTexture(texture->getTextureData()));
        }
    }
}

std::shared_ptr<engine::SkyboxGPUResource> engine::OpenGLRenderer::uploadSkybox(const engine::CubemapTexturePayload& payload)
{
    if (payload.faces.size() != 6)
    {
        logger.error("uploadSkybox requires 6 cubemap faces, got {}", payload.faces.size());

        return nullptr;
    }

    auto resource = std::make_shared<OpenGLSkyboxGPUResource>();

    // Create cubemap texture
    glGenTextures(1, &resource->cubemapTexture);
    glBindTexture(GL_TEXTURE_CUBE_MAP, resource->cubemapTexture);

    for (uint32_t i = 0; i < 6; ++i)
    {
        const auto& face = payload.faces[i];

        GLenum format = GL_RGB;

        switch (face.channels)
        {
        case 1:
            format = GL_RED;
            break;

        case 3:
            format = GL_RGB;
            break;

        case 4:
            format = GL_RGBA;
            break;

        default:
            logger.error("Unsupported cubemap face channel count: {}", face.channels);
            continue;
        }

        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, format, face.width, face.height, 0, format, GL_UNSIGNED_BYTE, face.pixels.data());
    }

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

    
    // Create cube geometry
    glGenVertexArrays(1, &resource->vao);
    glGenBuffers(1, &resource->vbo);

    glBindVertexArray(resource->vao);

    glBindBuffer(GL_ARRAY_BUFFER, resource->vbo);

    glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), skyboxVertices, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);

    glBindVertexArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);

    return resource;
}

std::shared_ptr<engine::FontGPUResource> engine::OpenGLRenderer::uploadUIText(const engine::FontData& fontData)
{
    if (fontData.glyphs.empty())
    {
        logger.error("OpenGLRenderer::uploadFont: No glyphs to upload");
        return nullptr;
    }

    auto resource = std::make_shared<OpenGLFontGPUResource>();

    // Save OpenGL state
    GLint previousVAO = 0;
    GLint previousVBO = 0;
    GLint previousTexture = 0;
    GLint previousUnpackAlignment = 0;
    GLint previousUnpackBuffer = 0;

    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &previousVAO);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &previousVBO);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousUnpackAlignment);
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &previousUnpackBuffer);

    const auto restoreState = [&]()
        {
            glBindVertexArray(static_cast<GLuint>(previousVAO));
            glBindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(previousVBO));
            glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture));
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, static_cast<GLuint>(previousUnpackBuffer));
            glPixelStorei(GL_UNPACK_ALIGNMENT, previousUnpackAlignment);
        };

    // Remove stale GL errors so upload validation is meaningful.
    while (glGetError() != GL_NO_ERROR)
    {
    }

    // FreeType glyph bitmaps use tightly packed grayscale pixels.
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // Ensure glTexImage2D reads from CPU memory, not a PBO offset.
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);

    // -----------------------------------
    // Upload glyph textures
    // -----------------------------------

    for (const auto& [character, glyph] : fontData.glyphs)
    {
        const int width = glyph.size.x;
        const int height = glyph.size.y;

        // Whitespace can have an empty bitmap.
        if (width <= 0 || height <= 0)
            continue;

        const size_t expectedSize = static_cast<size_t>(width) * static_cast<size_t>(height);

        if (glyph.pixels.size() != expectedSize)
        {
            logger.error("OpenGLRenderer::uploadFont: Invalid glyph bitmap");

            restoreState();
            resource->clean();

            return nullptr;
        }

        GLuint textureID = 0;

        glGenTextures(1, &textureID);

        if (textureID == 0)
        {
            logger.error("OpenGLRenderer::uploadFont: Failed to generate glyph texture");

            restoreState();
            resource->clean();

            return nullptr;
        }

        // Register ownership immediately for cleanup on failure.
        resource->glyphTextures.emplace(character, textureID);

        glBindTexture(GL_TEXTURE_2D, textureID);

        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, width, height, 0, GL_RED, GL_UNSIGNED_BYTE, glyph.pixels.data());

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR
        );

        const GLenum error = glGetError();

        if (error != GL_NO_ERROR)
        {
            logger.error("OpenGLRenderer::uploadFont: Failed to upload glyph");

            restoreState();
            resource->clean();

            return nullptr;
        }
    }

    // -----------------------------------
    // Create VAO / VBO
    // -----------------------------------

    glGenVertexArrays(1, &resource->VAO);
    glGenBuffers(1, &resource->VBO);

    if (resource->VAO == 0 || resource->VBO == 0)
    {
        logger.error("OpenGLRenderer::uploadFont: Failed to create VAO/VBO");

        restoreState();
        resource->clean();

        return nullptr;
    }

    glBindVertexArray(resource->VAO);

    glBindBuffer(GL_ARRAY_BUFFER, resource->VBO);

    // Six vertices, four floats per vertex:
    // position.xy + textureCoordinates.xy
    constexpr GLsizeiptr bufferSize = 6 * 4 * sizeof(float);
    glBufferData(GL_ARRAY_BUFFER, bufferSize, nullptr, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);

    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);

    const GLenum error = glGetError();

    // Restore state before returning.
    restoreState();

    if (error != GL_NO_ERROR)
    {
        logger.error("OpenGLRenderer::uploadFont: Failed to initialize glyph geometry");
        resource->clean();
        return nullptr;
    }

    return resource;
}

std::shared_ptr<engine::RectGPUResource> engine::OpenGLRenderer::uploadUIRectangle(const RectData& rectData)
{
    if (rectData.vertices.empty())
    {
        logger.error("OpenGLRenderer::uploadRect: empty vertex data");
        return nullptr;
    }

    constexpr size_t COMPONENTS_PER_VERTEX = 2;

    if (rectData.vertices.size() % COMPONENTS_PER_VERTEX != 0)
    {
        logger.error("OpenGLRenderer::uploadRect: invalid vertex data");
        return nullptr;
    }

    auto resource = std::make_shared<OpenGLRectGPUResource>();

    // Create vertex array
    glGenVertexArrays(1, &resource->VAO);

    if (resource->VAO == 0)
    {
        logger.error("OpenGLRenderer::uploadRect: failed to create VAO");
        return nullptr;
    }

    // Create vertex buffer
    glGenBuffers(1, &resource->VBO);

    if (resource->VBO == 0)
    {
        logger.error("OpenGLRenderer::uploadRect: failed to create VBO");
        return nullptr;
    }

    // Bind VAO
    glBindVertexArray(resource->VAO);

    // Bind VBO
    glBindBuffer(GL_ARRAY_BUFFER, resource->VBO);

    // Upload rectangle vertices
    glBufferData(GL_ARRAY_BUFFER, rectData.vertices.size() * sizeof(float), rectData.vertices.data(), GL_STATIC_DRAW);

    // Position attribute (location = 0)
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);

    // Unbind
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // Check OpenGL errors
    const GLenum error = glGetError();

    if (error != GL_NO_ERROR)
    {
        logger.error("OpenGLRenderer::uploadRect: OpenGL error {}", static_cast<unsigned int>(error));
        return nullptr;
    }

    return resource;
}

std::shared_ptr<engine::SpriteGPUResource> engine::OpenGLRenderer::uploadUISprite()
{
    // Shared quad geometry for all sprites
    constexpr float vertices[] =
    {
        // Position         // UV
        0.0f, 1.0f,          0.0f, 1.0f,
        1.0f, 0.0f,          1.0f, 0.0f,
        0.0f, 0.0f,          0.0f, 0.0f,

        0.0f, 1.0f,          0.0f, 1.0f,
        1.0f, 1.0f,          1.0f, 1.0f,
        1.0f, 0.0f,          1.0f, 0.0f
    };

    auto resource = std::make_shared<engine::OpenGLSpriteGPUResource>();

    // Create VAO
    glGenVertexArrays(1, &resource->VAO);

    if (resource->VAO == 0)
    {
        logger.error("OpenGLRenderer::uploadSprite: failed to create VAO");
        return nullptr;
    }

    // Create VBO
    glGenBuffers(1, &resource->VBO);

    if (resource->VBO == 0)
    {
        logger.error("OpenGLRenderer::uploadSprite: failed to create VBO");
        return nullptr;
    }


    // Remove stale GL errors so upload validation is meaningful.
    while (glGetError() != GL_NO_ERROR)
    {
    }


    // Configure vertex attributes
    glBindVertexArray(resource->VAO);

    glBindBuffer(GL_ARRAY_BUFFER, resource->VBO);

    // Upload vertex data
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // Attribute 0: vec4(position.xy, texCoord.xy)
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);

    // Unbind resources
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // Store vertex count
    resource->vertexCount = 6;

    const GLenum error = glGetError();

    if (error != GL_NO_ERROR)
    {
        logger.error("OpenGLRenderer::uploadSprite: OpenGL error {}", static_cast<unsigned int>(error));
        return nullptr;
    }

    return resource;
}

void engine::OpenGLRenderer::renderUIText(const engine::FontData& fontData, const std::shared_ptr<engine::FontGPUResource>& gpuResource, const std::string& text, float x, float y, float scale, const engine::Color& color, int viewportWidth, int viewportHeight)
{
    if (text.empty())
        return;

    if (!gpuResource)
    {
        logger.error("OpenGLRenderer::renderFont: Invalid GPU resource");
        return;
    }

    if (scale <= 0.0f)
    {
        logger.error("OpenGLRenderer::renderFont: Invalid scale");
        return;
    }

    if (viewportWidth <= 0 || viewportHeight <= 0)
    {
        logger.error("OpenGLRenderer::renderFont: Invalid viewport width or height");
        return;
    }

    if (!uiTextShader || !uiTextShader->isValid())
    {
        logger.error("OpenGLRenderer::renderFont: Invalid shader");
        return;
    }

    const auto resource = std::static_pointer_cast<OpenGLFontGPUResource>(gpuResource);
    if (!resource)
    {
        logger.error("OpenGLRenderer::renderFont: Invalid GPU font resource");
        return;
    }

    if (resource->VAO == 0 || resource->VBO == 0)
    {
        logger.error("OpenGLRenderer::renderFont: Invalid GPU VAO/VBO resource");
        return;
    }

    // Configure rendering state
    OpenGLHelper::enableBlending();
    OpenGLHelper::blend();

    // Text is rendered as a screen-space overlay.
    OpenGLHelper::disableDepthTest();
    OpenGLHelper::disableFaceCulling();

    // Use the glyph texture's own sampling parameters.
    glBindSampler(0, 0);

    // Configure text shader
    glm::mat4 projection = glm::ortho(0.0f, static_cast<float>(viewportWidth), 0.0f, static_cast<float>(viewportHeight));
    
    uiTextShader->use();
    uiTextShader->setInt("text", 0);
    uiTextShader->setMat4("projection", projection);
    uiTextShader->setVec3("textColor", color);

    // Texture unit 0
    // Assumes text sampler is assigned to unit 0.
    glActiveTexture(GL_TEXTURE0);

    // Bind font geometry
    glBindVertexArray(resource->VAO);
    glBindBuffer(GL_ARRAY_BUFFER, resource->VBO);

    // Render characters
    for (unsigned char c : text)
    {
        const char32_t character = static_cast<char32_t>(c);

        // Find glyph metrics
        const auto glyphIt = fontData.glyphs.find(character);

        if (glyphIt == fontData.glyphs.end())
            continue;

        const engine::GlyphData& glyph = glyphIt->second;

        // Glyph advance is stored in 1/64 pixel units.
        const float advance = (static_cast<float>(glyph.advance) / 64.0f) * scale;

        // Skip rendering glyphs without a visible bitmap.
        // Spaces still advance the cursor.
        if (glyph.size.x <= 0 || glyph.size.y <= 0)
        {
            x += advance;
            continue;
        }

        // Find the uploaded OpenGL glyph texture
        const auto textureIt = resource->glyphTextures.find(character);
        if (textureIt == resource->glyphTextures.end())
        {
            x += advance;
            continue;
        }

        const GLuint textureID = textureIt->second;

        if (textureID == 0)
        {
            x += advance;
            continue;
        }

        // Calculate glyph quad
        const float xpos = x + static_cast<float>(glyph.bearing.x) * scale;
        const float ypos = y - static_cast<float>(glyph.size.y - glyph.bearing.y) * scale;

        const float w = static_cast<float>(glyph.size.x) * scale;
        const float h = static_cast<float>(glyph.size.y) * scale;

        // CCW winding, matching the original UIText implementation.
        // Each vertex contains:
        // x, y, u, v
        const float vertices[6][4] =
        {
            { xpos,     ypos + h, 0.0f, 0.0f },
            { xpos,     ypos,     0.0f, 1.0f },
            { xpos + w, ypos,     1.0f, 1.0f },

            { xpos,     ypos + h, 0.0f, 0.0f },
            { xpos + w, ypos,     1.0f, 1.0f },
            { xpos + w, ypos + h, 1.0f, 0.0f }
        };

        // Bind glyph texture
        glBindTexture(GL_TEXTURE_2D, textureID);

        // Update dynamic VBO
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);

        // Draw character
        glDrawArrays(GL_TRIANGLES, 0, 6);

        // Advance cursor
        x += advance;
    }

    glBindVertexArray(0);
}

void engine::OpenGLRenderer::renderUIRectangle(const std::shared_ptr<RectGPUResource>& resource, const glm::vec2& position, const glm::vec2& size, float rotation, const Color& fillColor, const Color& borderColor, float borderThickness,  float borderRadius, const glm::vec2& viewportSize)
{
    if (!resource)
        return;

    const auto glResource = std::static_pointer_cast<OpenGLRectGPUResource>(resource);
    if (!glResource)
    {
        logger.error("OpenGLRenderer::renderUIRectangle: invalid GPU resource");
        return;
    }

    if (glResource->VAO == 0 || glResource->VBO == 0)
    {
        logger.error("OpenGLRenderer::renderUIRectangle: Invalid GPU VAO/VBO resource");
        return;
    }

    // Validate dimensions
    if (size.x <= 0.0f || size.y <= 0.0f)
    {
        logger.warn("OpenGLRenderer::renderUIRectangle: Invalid rect size");
        return;
    }

    if (viewportSize.x <= 0.0f || viewportSize.y <= 0.0f)
    {
        logger.error("OpenGLRenderer::renderUIRectangle: Invalid viewport width or height");
        return;
    }

    // Validate shader
    if (!uiRectShader || !uiRectShader->isValid())
    {
        logger.error("OpenGLRenderer::renderUIRectangle: Invalid shader");
        return;
    }

    // Projection matrix
    // Top-left origin, Y grows downward
    const glm::mat4 projection = glm::ortho(0.0f, viewportSize.x, viewportSize.y, 0.0f);

    // Model matrix
    glm::mat4 model(1.0f);

    // Translate to rectangle position
    model = glm::translate(model, glm::vec3(position, 0.0f));

    // Move rotation pivot to rectangle center
    model = glm::translate(model, glm::vec3(size.x * 0.5f, size.y * 0.5f, 0.0f));

    // Rotate around Z axis
    model = glm::rotate(model, glm::radians(rotation), glm::vec3(0.0f, 0.0f, 1.0f));

    // Move pivot back
    model = glm::translate(model, glm::vec3(-size.x * 0.5f, -size.y * 0.5f, 0.0f));

    // Scale unit rectangle
    model = glm::scale(model, glm::vec3(size, 1.0f));

    // Border parameters
    const float maxRadius = std::min(size.x, size.y) * 0.5f;
    const float radiusPx = std::clamp(borderRadius, 0.0f, maxRadius);
    const float borderPx = std::clamp(borderThickness, 0.0f, maxRadius);

    // Shader uniforms
    uiRectShader->use();
    uiRectShader->setMat4("projection", projection);
    uiRectShader->setMat4("model", model);
    uiRectShader->setVec4("fillColor", fillColor);
    uiRectShader->setVec4("borderColor", borderColor);
    uiRectShader->setVec2("rectSize", size);
    uiRectShader->setFloat("radiusPx", radiusPx);
    uiRectShader->setFloat("borderPx", borderPx);

    // Configure UI rendering
    OpenGLHelper::enableBlending();
    OpenGLHelper::blend();
    OpenGLHelper::disableDepthTest();

    // Draw rectangle
    glBindVertexArray(glResource->VAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    glBindVertexArray(0);
}

void engine::OpenGLRenderer::renderUISprite(const engine::SpriteData& spriteData)
{
    if (!spriteData.texture)
        return;

    if (!uiSpriteShader || !uiSpriteShader->isValid())
        return;

    // Get shared sprite geometry
    auto resource = std::static_pointer_cast<OpenGLSpriteGPUResource>(m_spriteGPUResource); // shared, only one for all sprites

    if (!resource || resource->VAO == 0)
    {
        logger.error("OpenGLRenderer::renderUISprite: invalid sprite GPU resource");
        return;
    }

    // Get texture GPU resource
    auto textureGPUResource = spriteData.texture->getGPUResource();

    // Lazy GPU upload
    if (!textureGPUResource)
    {
        const auto& textureData = spriteData.texture->getTextureData();

        // CPU texture data must be available
        if (textureData.width <= 0 || textureData.height <= 0)
            return;

        textureGPUResource = uploadTexture(textureData);

        if (!textureGPUResource)
        {
            logger.error("OpenGLRenderer::renderUISprite: texture upload failed");
            return;
        }

        spriteData.texture->setGPUResource(textureGPUResource);
    }

    // Get OpenGL-specific texture resource
    auto gpuResource = std::static_pointer_cast<OpenGLTextureGPUResource>(textureGPUResource);
    if (!gpuResource)
    {
        logger.error("OpenGLRenderer::renderUISprite: invalid texture GPU resource");
        return;
    }

    logger.trace(
        "UISprite: OpenGL texture ID = {}",
        gpuResource->getTextureID()
    );

    const GLuint textureID = gpuResource->getTextureID();
    if (textureID == 0)
        return;








    // Model matrix
    glm::mat4 model{ 1.0f };

    model = glm::translate(model, glm::vec3(spriteData.position, 0.0f));

    // Move rotation pivot to sprite center
    model = glm::translate(model, glm::vec3(spriteData.size.x * 0.5f, spriteData.size.y * 0.5f, 0.0f));

    // Rotate
    model = glm::rotate(model, glm::radians(spriteData.rotation), glm::vec3(0.0f, 0.0f, 1.0f));

    // Move rotation pivot back
    model = glm::translate(model, glm::vec3(-spriteData.size.x * 0.5f, -spriteData.size.y * 0.5f, 0.0f));

    // Scale
    model = glm::scale(model, glm::vec3(spriteData.size, 1.0f));

    // Shader
    uiSpriteShader->use();
    uiSpriteShader->setMat4("projection", spriteData.projection);
    uiSpriteShader->setMat4("model", model);
    uiSpriteShader->setVec3("spriteColor", spriteData.color);

    

    // Configure rendering state
    OpenGLHelper::enableBlending();
    OpenGLHelper::blend();

    // Text is rendered as a screen-space overlay.
    OpenGLHelper::disableDepthTest();
    OpenGLHelper::disableFaceCulling();



    // Bind texture
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);

    // Render
    glBindVertexArray(resource->VAO);
    glDrawArrays(GL_TRIANGLES, 0, resource->vertexCount);

    glBindVertexArray(0);
}

std::shared_ptr<engine::TextureGPUResource> engine::OpenGLRenderer::uploadTexture(const engine::TextureData& textureData)
{
    /*auto checkGLError = [&](const char* operation)
        {
            bool failed = false;

            GLenum error;

            while ((error = glGetError()) != GL_NO_ERROR)
            {
                logger.error(
                    "OpenGLRenderer::uploadTexture [{}]: GL error 0x{:X}",
                    operation,
                    static_cast<unsigned int>(error)
                );

                failed = true;
            }

            return failed;
        };*/

    // Remove stale GL errors so upload validation is meaningful.
    while (glGetError() != GL_NO_ERROR)
    {
    }

    
    if (textureData.pixels.empty() && textureData.ktxTexture == nullptr)
    {
        logger.error("OpenGLRenderer uploadTexture failed (no texture data).");
        return nullptr;
    }

    logger.info(
        "Texture: {}x{}, channels={}, pixels={}",
        textureData.width,
        textureData.height,
        textureData.channels,
        textureData.pixels.size()
    );

    const bool srgb = hasFlag(textureData.flags, TextureFlag_sRGB);
    const bool generateMipmaps = hasFlag(textureData.flags, TextureFlag_GenerateMipmaps);
    const bool shouldRepeat = hasFlag(textureData.flags, TextureFlag_RepeatTexture);

    //checkGLError("before upload");
    GLuint textureID{};

    //
    // KTX / KTX2 upload path
    //
    if (textureData.ktxTexture)
    {
        GLenum target{};
        GLenum glerror{};

        KTX_error_code result = ktxTexture_GLUpload(textureData.ktxTexture, &textureID, &target, &glerror);
        if (result != KTX_SUCCESS)
        {
            logger.error("Failed to upload KTX texture: {}", ktxErrorString(result));
            return nullptr;
        }

        glBindTexture(target, textureID);

        // texture wrapping and repeating
        glTexParameteri(target, GL_TEXTURE_WRAP_S, shouldRepeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
        glTexParameteri(target, GL_TEXTURE_WRAP_T, shouldRepeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);

        // texture filtering
        glTexParameteri(target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(target, GL_TEXTURE_MIN_FILTER, generateMipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);

#ifdef _DEBUG
        GLenum error = glGetError();
        if (error != GL_NO_ERROR) {
            logger.warn("OpenGL error after KTX upload ({}x{}) : {}", textureData.width, textureData.height, error);
        }
#endif

        glBindTexture(target, 0);

        int level = 0;
        int w = textureData.width;

        while (w > TARGET_THUMB_SIZE)
        {
            w >>= 1;
            ++level;
        }

        auto resource = std::make_shared<OpenGLTextureGPUResource>(textureID, static_cast<ubyte>(level));

        return resource;
    }

    //
    // Standard image upload path (png/jpg/tga/etc.)
    //
    glGenTextures(1, &textureID);
    //checkGLError("glGenTextures");

    if (textureID == 0)
    {
        logger.error("OpenGLRenderer upload RAW texture failed (glGenTextures).");
        return nullptr;
    }

    glBindTexture(GL_TEXTURE_2D, textureID);
    //checkGLError("glBindTexture");

    GLenum externalFormat{};
    GLenum internalFormat{};

    switch (textureData.format)
    {
    case TextureFormat::R8:
        externalFormat = GL_RED;
        internalFormat = GL_R8;
        break;

    case TextureFormat::RGB8:
        externalFormat = GL_RGB;
        internalFormat = srgb ? GL_SRGB8 : GL_RGB8;
        break;

    case TextureFormat::RGBA8:
        externalFormat = GL_RGBA;
        internalFormat = srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8;
        break;

    default:
        logger.error("OpenGLRenderer upload RAW texture failed (Unsupported texture format).");
        glDeleteTextures(1, &textureID);
        return nullptr;
    }

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    //checkGLError("glPixelStorei");

    // texture wrapping and repeating
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, shouldRepeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, shouldRepeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);

    // texture filtering
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, generateMipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);

    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, textureData.width, textureData.height, 0, externalFormat, GL_UNSIGNED_BYTE, textureData.pixels.data());
    //checkGLError("glTexImage2D");


    if (generateMipmaps)
    {
        glGenerateMipmap(GL_TEXTURE_2D);
        const int fullLevelCount = 1 + static_cast<int>(std::floor(std::log2(static_cast<float>(std::max(textureData.width, textureData.height)))));
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, fullLevelCount - 1);
    }
    else
    {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    }

    int level = 0;
    int w = textureData.width;

    while (w > TARGET_THUMB_SIZE)
    {
        w >>= 1;
        ++level;
    }

#ifdef _DEBUG
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        logger.warn("OpenGLRenderer upload RAW texture failed (OpenGL error after texture upload {}x{}).", textureData.width, textureData.height);
    }
#endif

    glBindTexture(GL_TEXTURE_2D, 0);

    return std::make_shared<OpenGLTextureGPUResource>(textureID, static_cast<ubyte>(level));
}


std::shared_ptr<engine::TextureGPUResource> engine::OpenGLRenderer::uploadHDRTexture(const engine::HDRTextureData& textureData)
{
    GLuint textureID{};

    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    if (textureData.channels != 3 && textureData.channels != 4)
    {
        logger.error("Unsupported HDR texture channel count: {}", textureData.channels);
        return nullptr;
    }

    const GLenum internalFormat = (textureData.channels == 4) ? GL_RGBA32F : GL_RGB32F;
    const GLenum externalFormat = (textureData.channels == 4) ? GL_RGBA : GL_RGB;


    const bool generateMipmaps = hasFlag(textureData.flags, TextureFlag_GenerateMipmaps);
    const bool shouldRepeat = hasFlag(textureData.flags, TextureFlag_RepeatTexture);


    // texture wrapping and repeating
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, shouldRepeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, shouldRepeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);

    // texture filtering
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, generateMipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);

    // texture upload to GPU
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, textureData.width, textureData.height, 0, externalFormat, GL_FLOAT, textureData.pixels.data());

    if (generateMipmaps)
    {
        glGenerateMipmap(GL_TEXTURE_2D);
        const int fullLevelCount = 1 + static_cast<int>(std::floor(std::log2(static_cast<float>(std::max(textureData.width, textureData.height)))));
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, fullLevelCount - 1);
    }
    else
    {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    }

    int level = 0;
    int w = textureData.width;

    while (w > TARGET_THUMB_SIZE)
    {
        w >>= 1;
        ++level;
    }

    glBindTexture(GL_TEXTURE_2D, 0);

    auto resource = std::make_shared<OpenGLTextureGPUResource>(textureID, static_cast<ubyte>(level));

    return resource;
}

std::shared_ptr<engine::TextureGPUResource> engine::OpenGLRenderer::createMTexture()
{
    GLuint textureID = 0;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 64, 64, 0, GL_RGBA, GL_FLOAT, LTC1);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glBindTexture(GL_TEXTURE_2D, 0);

    return std::make_shared<OpenGLTextureGPUResource>(textureID);
}

std::shared_ptr<engine::TextureGPUResource> engine::OpenGLRenderer::createLUTTexture()
{
    GLuint textureID = 0;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 64, 64, 0, GL_RGBA, GL_FLOAT, LTC2);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glBindTexture(GL_TEXTURE_2D, 0);

    return std::make_shared<OpenGLTextureGPUResource>(textureID);
}


void engine::OpenGLRenderer::enableDepthTest(bool enable)
{
    // enable z buffer (depth test) to have correct objects depth ordering
    if (enable)
        OpenGLHelper::enableDepthTest();
    else
        OpenGLHelper::disableDepthTest();
}

void engine::OpenGLRenderer::enableStencilTest(bool enable)
{
    // enable stencil buffer (stencil test) to have objects outlining
    if (enable)
        OpenGLHelper::enableStencilTest();
    else
        OpenGLHelper::disableStencilTest();
}

void engine::OpenGLRenderer::enableFaceCulling(bool enable)
{
    if (enable)
    {
        // optim : do not display hidden faces
        // consistent winding orders needed (counter-clockwise by default)
        OpenGLHelper::enableFaceCulling();
        OpenGLHelper::setCullFace(GL_BACK);
        OpenGLHelper::setFrontFace(GL_CCW);
    }
    else
    {
        OpenGLHelper::disableFaceCulling();
    }
}

void engine::OpenGLRenderer::enableWireframeMode(bool enable)
{
    if (enable)
        OpenGLHelper::enableWireframe();
    else
        OpenGLHelper::disableWireframe();
}

void engine::OpenGLRenderer::updateEditorPropertySettings(int width, int height)
{
    // backend specific settings
    const SceneSettings& settings = engine::Singleton::getInstance()->sceneSettings();

    // solid/wireframe polygons
    static bool lastRenderModeWireframe = settings.drawAsWireframe;
    if (lastRenderModeWireframe != settings.drawAsWireframe)
    {
        enableWireframeMode(settings.drawAsWireframe);
        lastRenderModeWireframe = settings.drawAsWireframe;
    }

    // enable/disable back face culling
    static bool lastEnableFaceCulling = settings.enableFaceCulling;
    if (lastEnableFaceCulling != settings.enableFaceCulling)
    {
        enableFaceCulling(settings.enableFaceCulling);
        lastEnableFaceCulling = settings.enableFaceCulling;
    }

    // common settings
    Renderer::updateEditorPropertySettings(width, height);
}


/// <summary>
/// Init a very basic frame buffer (SDR, no anti aliasing)
/// </summary>
/// <param name="width"></param>
/// <param name="height"></param>
void engine::OpenGLRenderer::initColorFramebuffer(int width, int height)
{
    // create framebuffer
    glGenFramebuffers(1, &m_colorFramebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, m_colorFramebuffer);
    // create a color attachment texture
    glGenTextures(1, &m_textureColorBuffer);
    glBindTexture(GL_TEXTURE_2D, m_textureColorBuffer);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_textureColorBuffer, 0);
    // create a renderbuffer object for depth and stencil attachment (we won't be sampling these)
    glGenRenderbuffers(1, &m_rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, m_rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height); // use a single renderbuffer object for both a depth AND stencil buffer.
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, m_rbo); // now actually attach it
    // now that we actually created the framebuffer and added all attachments we want to check if it is actually complete now
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        std::cerr << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!" << std::endl;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

/// <summary>
/// Init a frame buffer that will support anti aliasing
/// </summary>
/// <param name="width"></param>
/// <param name="height"></param>
void engine::OpenGLRenderer::initColorFramebufferMSAA(int width, int height, const ubyte samples)
{
    // 1. Create multisampled framebuffer
    glGenFramebuffers(1, &m_colorFramebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, m_colorFramebuffer);

    // 2. Create a multisampled color renderbuffer
    GLuint colorRBO;
    glGenRenderbuffers(1, &colorRBO);
    glBindRenderbuffer(GL_RENDERBUFFER, colorRBO);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_RGB8, width, height);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, colorRBO);

    // 3. Create a multisampled depth+stencil renderbuffer
    glGenRenderbuffers(1, &m_rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, m_rbo);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_DEPTH24_STENCIL8, width, height);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, m_rbo);

    // 4. Check completeness
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        std::cerr << "ERROR::FRAMEBUFFER:: MSAA Framebuffer is not complete!" << std::endl;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // Create a non-MSAA COLOR TEXTURE to resolve into
    glGenTextures(1, &m_textureColorBuffer);
    glBindTexture(GL_TEXTURE_2D, m_textureColorBuffer);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Create an FBO that attaches the resolved texture (to receive blit)
    glGenFramebuffers(1, &m_resolveFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, m_resolveFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_textureColorBuffer, 0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        std::cerr << "ERROR::FRAMEBUFFER:: Resolve Framebuffer is not complete!" << std::endl;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

/// <summary>
/// Init a frame buffer that will support HDR and anti aliasing
/// </summary>
/// <param name="width"></param>
/// <param name="height"></param>
void engine::OpenGLRenderer::initHDRColorFramebufferMSAA(int width, int height, const ubyte samples)
{
    glGenFramebuffers(1, &m_colorFramebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, m_colorFramebuffer);

    // MSAA color renderbuffer — use FLOATING POINT for HDR
    GLuint colorRBO = 0;
    glGenRenderbuffers(1, &colorRBO);
    glBindRenderbuffer(GL_RENDERBUFFER, colorRBO);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_RGBA16F, width, height);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, colorRBO);

    // MSAA depth-stencil
    glGenRenderbuffers(1, &m_rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, m_rbo);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_DEPTH24_STENCIL8, width, height);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, m_rbo);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "ERROR: MSAA HDR framebuffer incomplete\n";
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // Create a non-MSAA floating-point COLOR TEXTURE to resolve into
    glGenTextures(1, &m_textureColorBuffer);
    glBindTexture(GL_TEXTURE_2D, m_textureColorBuffer);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Create an FBO that attaches the resolved texture (to receive blit)
    glGenFramebuffers(1, &m_resolveFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, m_resolveFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_textureColorBuffer, 0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "ERROR: Resolve framebuffer incomplete\n";
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}



void engine::OpenGLRenderer::initDepthMapFramebuffer(GLsizei shadowSize)
{
    const SceneSettings& settings = engine::Singleton::getInstance()->sceneSettings();

    // Always initialize the dummy cube map (only once)
    initDummyCubeMap();

    // If there are no lights, use the dummy cube map
    if (m_lights.empty())
    {
        m_textureDepthMapBuffer = m_dummyCubeMapTexture;
        return;
    }

    std::shared_ptr<Light> firstLight = m_lights[0];
    if (firstLight->getTypeID() == LightType::point)
        initPointLightDepthMapFramebuffer(static_cast<GLsizei>(settings.shadowMapsTextureSize));
    else
        initSpotLightDepthMapFramebuffer(static_cast<GLsizei>(settings.shadowMapsTextureSize));

    // If no real depth map was created (e.g., no point light), use the dummy
    if (m_textureDepthMapBuffer == 0)
        m_textureDepthMapBuffer = m_dummyCubeMapTexture;
}


/// <summary>
/// Spot light and directional light only !!!!
/// </summary>
void engine::OpenGLRenderer::initSpotLightDepthMapFramebuffer(GLsizei shadowSize)
{
    // create depth framebuffer
    glGenFramebuffers(1, &m_depthMapFramebuffer);
    // create depth texture
    glGenTextures(1, &m_textureDepthMapBuffer);
    glBindTexture(GL_TEXTURE_2D, m_textureDepthMapBuffer);
    //glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, shadowSize, shadowSize, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, shadowSize, shadowSize, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float borderColor[] = { 1.0, 1.0, 1.0, 1.0 };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
    // attach depth texture as FBO's depth buffer
    glBindFramebuffer(GL_FRAMEBUFFER, m_depthMapFramebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, m_textureDepthMapBuffer, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // shader configuration for visual debugging
    // -----------------------------------------
    //depthMapToQuadShader.use();
    //depthMapToQuadShader.setInt("depthMap", 0);
}

/// <summary>
/// Omnilight only !!!!
/// </summary>
void engine::OpenGLRenderer::initPointLightDepthMapFramebuffer(GLsizei shadowSize)
{
    glGenFramebuffers(1, &m_depthMapFramebuffer);
    // create depth cubemap texture
    glGenTextures(1, &m_textureDepthMapBuffer);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m_textureDepthMapBuffer);
    for (unsigned int i = 0; i < 6; ++i)
    {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_DEPTH_COMPONENT, shadowSize, shadowSize, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    }

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    // REQUIRED for samplerCube ????????????????
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_COMPARE_MODE, GL_NONE);

    // attach depth texture as FBO's depth buffer
    glBindFramebuffer(GL_FRAMEBUFFER, m_depthMapFramebuffer);
    glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, m_textureDepthMapBuffer, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);


    // shader configuration
    // --------------------
    //cubeFaceDebugShader.use();
    //cubeFaceDebugShader.setInt("uCubeMap", 0);
    //cubeFaceDebugShader.setInt("uFaceIndex", 1);
}


void engine::OpenGLRenderer::initDummyCubeMap()
{
    glGenTextures(1, &m_dummyCubeMapTexture);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m_dummyCubeMapTexture);

    // Allocate a 1x1 white texture for all 6 faces
    float white = 1.0f;
    for (unsigned int i = 0; i < 6; ++i)
    {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_DEPTH_COMPONENT, 1, 1, 0, GL_DEPTH_COMPONENT, GL_FLOAT, &white);
    }

    // Set texture parameters
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_COMPARE_MODE, GL_NONE);

    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
}

void engine::OpenGLRenderer::computeDepthMapFramebuffer(
    GLsizei width, GLsizei height, bool enableShadows,
    GLsizei shadowMapsTextureSize, std::unique_ptr<Shader>& shader, std::unique_ptr<Shader>& shaderTessellation,
    std::function<void(std::unique_ptr<Shader>&, std::unique_ptr<Shader>&)> update)
{
    if (m_lights.empty())
    {
        // No lights: bind the dummy cube map and skip shadow computation (not tested yet)
        glActiveTexture(GL_TEXTURE0 + U_SHADOW_MAP_CUBE);
        glBindTexture(GL_TEXTURE_CUBE_MAP, m_dummyCubeMapTexture);

        // Set shader uniforms (shadows disabled)
        if (shader->getShaderType() == ShaderType::BlinnPhong || shader->getShaderType() == ShaderType::PBR)
        {
            shader->use();
            shader->setInt("texture_shadowMapCube", U_SHADOW_MAP_CUBE);
            shader->setBool("enableShadows", false);
        }

        if (m_supportTessellation && (shaderTessellation->getShaderType() == ShaderType::BlinnPhongTessellation || shaderTessellation->getShaderType() == ShaderType::PBRTessellation))
        {
            shaderTessellation->use();
            shaderTessellation->setInt("texture_shadowMapCube", U_SHADOW_MAP_CUBE);
            shaderTessellation->setBool("enableShadows", false);
        }
        update(shader, shaderTessellation);
        return;
    }

    std::shared_ptr<Light> firstLight = m_lights[0];
    firstLight->setIsShadowCaster(true);

    if (firstLight->getTypeID() == LightType::point)
        computePointLightDepthMapFramebuffer(shader, shaderTessellation, width, height, enableShadows, shadowMapsTextureSize, update, firstLight);
    else
        computeSpotLightDepthMapFramebuffer(shader, shaderTessellation, width, height, enableShadows, shadowMapsTextureSize, update, firstLight);
}


/// <summary>
/// Compute a very basic frame buffer (SDR)
/// </summary>
/// <param name="settings"></param>
void engine::OpenGLRenderer::computeColorFramebuffer(const SceneSettings& settings)
{
    //draw color framebuffer to screen

    // IMPORTANT: restore to fill before drawing the screen quad
    OpenGLHelper::disableWireframe();

    //now bind back to default framebuffer and draw a quad plane with the attached framebuffer color texture
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    OpenGLHelper::disableDepthTest(); // disable depth test so screen-space quad isn't discarded due to depth test.
    // clear all relevant buffers
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f); // set clear color (not really necessary actually, since we won't be able to see behind the quad anyways)
    glClear(GL_COLOR_BUFFER_BIT);

    screenShader->use();
    screenShader->setInt("screenTexture", 0);
    screenShader->setFloat("exposure", settings.exposure);
    screenShader->setBool("useGamma", settings.enableGammaCorrection);
    screenShader->setBool("useToneMapping", settings.enableToneMapping);
    screenShader->setInt("applyPostProcessFx", static_cast<int>(settings.applyPostProcessFx));

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_textureColorBuffer);	// use the color attachment texture as the texture of the quad plane

    // render HDR framebuffer to screen as a big fullscreen quad
    renderQuad();
}

/// <summary>
/// Compute a frame buffer that will support HDR
/// </summary>
/// <param name="width"></param>
/// <param name="height"></param>
/// <param name="settings"></param>
void engine::OpenGLRenderer::computeHDRColorFramebuffer(int width, int height, const SceneSettings& settings)
{
    // IMPORTANT: restore to fill before drawing the screen quad
    OpenGLHelper::disableWireframe();

    // Bind default framebuffer (usually SDR)
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    OpenGLHelper::disableDepthTest();
    glViewport(0, 0, width, height);

    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);



    if (settings.enableBloom)
    {
        m_bloomFinalShader->use();
        m_bloomFinalShader->setInt("screenTexture", 0);
        m_bloomFinalShader->setInt("bloomTexture", 1);

        m_bloomFinalShader->setBool("useBloom", settings.enableBloom);
        m_bloomFinalShader->setBool("useToneMapping", settings.enableToneMapping);
        m_bloomFinalShader->setBool("useGamma", settings.enableGammaCorrection);

        m_bloomFinalShader->setFloat("exposure", settings.exposure);
        m_bloomFinalShader->setFloat("bloomStrength", settings.bloomStrength);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, m_textureColorBuffer);

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, m_finalBloomTexture);
    }
    else
    {
        screenShader->use();
        screenShader->setInt("screenTexture", 0);
        screenShader->setFloat("exposure", settings.exposure);
        screenShader->setBool("useGamma", settings.enableGammaCorrection);
        screenShader->setBool("useToneMapping", settings.enableToneMapping);
        screenShader->setInt("applyPostProcessFx", static_cast<int>(settings.applyPostProcessFx));

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, m_textureColorBuffer); // resolved non-MSAA float texture

        // render HDR framebuffer to screen as a big fullscreen quad
        renderQuad();
    }

    renderQuad();
}


/// <summary>
/// Spotlight and directional lights only !!!!!
/// </summary>
void engine::OpenGLRenderer::computeSpotLightDepthMapFramebuffer(std::unique_ptr<Shader>& shader, std::unique_ptr<Shader>& shaderTessellation, ushort width, ushort height, bool enableShadows, ushort shadowSize, std::function<void(std::unique_ptr<Shader>&, std::unique_ptr<Shader>&)> update, std::shared_ptr<engine::Light> light)
{
    // 1. render depth of scene to texture (from light's perspective)
    // --------------------------------------------------------------

    float near_plane = 0.1f;  // Previously 1.0f
    float far_plane = 100.0f;  // Previously 7.5f

    glm::mat4 lightProjection{};

    auto spot = std::dynamic_pointer_cast<engine::SpotLight>(light);
    if (spot)
    {
        // spot light
        //float cutOff = spot->getCutoff();
        //lightProjection = glm::perspective(glm::radians(2.0f * cutOff), 1.0f, near_plane, far_plane);

        // don't understand why having better looking result with that ???
        lightProjection = glm::ortho(-20.0f, 20.0f, -20.0f, 20.0f, near_plane, far_plane);
    }
    else
    {
        // directional light
        lightProjection = glm::ortho(-20.0f, 20.0f, -20.0f, 20.0f, near_plane, far_plane);
    }

    glm::mat4 lightView = glm::lookAt(light->getPosition(), light->getTarget(), glm::vec3(0.0, 1.0, 0.0));
    glm::mat4 lightSpaceMatrix = lightProjection * lightView;

    // render scene from light's point of view
    directionalDepthMapShader->use();
    directionalDepthMapShader->setMat4("lightSpaceMatrix", lightSpaceMatrix);

    if (m_supportTessellation)
    {
        directionalDepthMapTessellationShader->use();
        directionalDepthMapTessellationShader->setMat4("lightSpaceMatrix", lightSpaceMatrix);
    }


    glViewport(0, 0, (GLsizei)shadowSize, (GLsizei)shadowSize);
    glBindFramebuffer(GL_FRAMEBUFFER, m_depthMapFramebuffer);
    glClear(GL_DEPTH_BUFFER_BIT);


    OpenGLHelper::enableDepthBiasingForFilledPolygons(); // fix peter panning
    OpenGLHelper::setPolygonOffset(2.0f, 4.0f); // Adjust these values to fine-tune shadow biasing
    update(directionalDepthMapShader, directionalDepthMapTessellationShader);
    OpenGLHelper::disableDepthBiasingForFilledPolygons();

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // reset viewport
    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);



    // 2. render scene as normal using the previously generated depth/shadow map  
    // -------------------------------------------------------------------------
    ShaderType type = shader->getShaderType();
    ShaderType typeTessellation = shaderTessellation->getShaderType();

    if (type == ShaderType::BlinnPhong || type == ShaderType::PBR)
    {
        shader->use();
        shader->setMat4("lightSpaceMatrix", lightSpaceMatrix);
        shader->setBool("enableShadows", enableShadows);
    }

    if (m_supportTessellation && (typeTessellation == ShaderType::BlinnPhongTessellation || typeTessellation == ShaderType::PBRTessellation))
    {
        shaderTessellation->use();
        shaderTessellation->setMat4("lightSpaceMatrix", lightSpaceMatrix);
        shaderTessellation->setBool("enableShadows", enableShadows);
    }

    // update user stuffs
    update(shader, shaderTessellation);


    glActiveTexture(GL_TEXTURE0 + U_SHADOW_MAP);
    glBindTexture(GL_TEXTURE_2D, m_textureDepthMapBuffer);

    shader->use();
    shader->setInt("texture_shadowMap", U_SHADOW_MAP);

    if (m_supportTessellation)
    {
        shaderTessellation->use();
        shaderTessellation->setInt("texture_shadowMap", U_SHADOW_MAP);
    }

    // render Depth map to quad for visual debugging
    // ---------------------------------------------
    //depthMapToQuadShader.use();
    //depthMapToQuadShader.setFloat("near_plane", near_plane);
    //depthMapToQuadShader.setFloat("far_plane", far_plane);
    //glActiveTexture(GL_TEXTURE0);
    //glBindTexture(GL_TEXTURE_2D, textureDepthMapBuffer);
    //depthMapToQuadShader.setInt("depthMap", 0);


    //// test depth map (also comment computeColorFramebuffer);
    //renderQuad();
}


void engine::OpenGLRenderer::computePointLightDepthMapFramebuffer(
    std::unique_ptr<Shader>& shader, std::unique_ptr<Shader>& shaderTessellation, ushort width, ushort height,
    bool enableShadows, ushort shadowSize, std::function<void(std::unique_ptr<Shader>&, std::unique_ptr<Shader>&)> update,
    std::shared_ptr<engine::Light> light)
{
    // 0. create depth cubemap transformation matrices
    float near_plane = 1.0f;
    float far_plane = 25.0f;
    glm::mat4 shadowProj = glm::perspective(glm::radians(90.0f), 1.0f, near_plane, far_plane);

    std::vector<glm::mat4> shadowTransforms;
    shadowTransforms.push_back(shadowProj * glm::lookAt(light->getPosition(), light->getPosition() + glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, -1.0f, 0.0f)));
    shadowTransforms.push_back(shadowProj * glm::lookAt(light->getPosition(), light->getPosition() + glm::vec3(-1.0f, 0.0f, 0.0f), glm::vec3(0.0f, -1.0f, 0.0f)));
    shadowTransforms.push_back(shadowProj * glm::lookAt(light->getPosition(), light->getPosition() + glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f)));
    shadowTransforms.push_back(shadowProj * glm::lookAt(light->getPosition(), light->getPosition() + glm::vec3(0.0f, -1.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f)));
    shadowTransforms.push_back(shadowProj * glm::lookAt(light->getPosition(), light->getPosition() + glm::vec3(0.0f, 0.0f, 1.0f), glm::vec3(0.0f, -1.0f, 0.0f)));
    shadowTransforms.push_back(shadowProj * glm::lookAt(light->getPosition(), light->getPosition() + glm::vec3(0.0f, 0.0f, -1.0f), glm::vec3(0.0f, -1.0f, 0.0f)));

    // 1. render scene to depth cubemap (only if shadows are enabled)
    if (light->isShadowCaster())
    {
        glViewport(0, 0, shadowSize, shadowSize);
        glBindFramebuffer(GL_FRAMEBUFFER, m_depthMapFramebuffer);
        glClear(GL_DEPTH_BUFFER_BIT);

        pointDepthMapShader->use();
        for (unsigned int i = 0; i < 6; ++i)
            pointDepthMapShader->setMat4("shadowMatrices[" + std::to_string(i) + "]", shadowTransforms[i]);
        pointDepthMapShader->setFloat("far_plane", far_plane);
        pointDepthMapShader->setVec3("lightPos", light->getPosition());

        if (m_supportTessellation)
        {
            pointDepthMapTessellationShader->use();
            for (unsigned int i = 0; i < 6; ++i)
                pointDepthMapTessellationShader->setMat4("shadowMatrices[" + std::to_string(i) + "]", shadowTransforms[i]);
            pointDepthMapTessellationShader->setFloat("far_plane", far_plane);
            pointDepthMapTessellationShader->setVec3("lightPos", light->getPosition());
        }

        update(pointDepthMapShader, pointDepthMapTessellationShader);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    // 2. render scene as normal
    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::mat4 projection = glm::perspective(glm::radians(m_camera->getZoom()), (float)width / (float)height, 0.1f, 100.0f);
    glm::mat4 view = m_camera->getViewMatrix();

    ShaderType type = shader->getShaderType();
    ShaderType typeTessellation = shaderTessellation->getShaderType();

    if (type == ShaderType::BlinnPhong || type == ShaderType::PBR)
    {
        shader->use();
        shader->setMat4("projection", projection);
        shader->setMat4("view", view);
        shader->setVec3("viewPos", m_camera->position);
        shader->setBool("enableShadows", enableShadows);
        shader->setFloat("far_plane", far_plane);
    }

    if (m_supportTessellation && (typeTessellation == ShaderType::BlinnPhongTessellation || typeTessellation == ShaderType::PBRTessellation))
    {
        shaderTessellation->use();
        shaderTessellation->setMat4("projection", projection);
        shaderTessellation->setMat4("view", view);
        shaderTessellation->setVec3("viewPos", m_camera->position);
        shaderTessellation->setBool("enableShadows", enableShadows);
        shaderTessellation->setFloat("far_plane", far_plane);
    }

    update(shader, shaderTessellation);

    // Bind the real or dummy cube map to U_SHADOW_MAP_CUBE
    glActiveTexture(GL_TEXTURE0 + U_SHADOW_MAP_CUBE);
    glBindTexture(GL_TEXTURE_CUBE_MAP, light->isShadowCaster() ? m_textureDepthMapBuffer : m_dummyCubeMapTexture);

    if (type == ShaderType::BlinnPhong || type == ShaderType::PBR)
    {
        shader->use();
        shader->setInt("texture_shadowMapCube", U_SHADOW_MAP_CUBE);
        shader->setBool("hasShadowMapCube", light->isShadowCaster());

        if (m_supportTessellation)
        {
            shaderTessellation->use();
            shaderTessellation->setInt("texture_shadowMapCube", U_SHADOW_MAP_CUBE);
            shaderTessellation->setBool("hasShadowMapCube", light->isShadowCaster());
        }
    }
}

//void engine::OpenGLRenderer::initSpriteRenderData()
//{
//    if (m_spriteVAO != 0)
//        return;
//
//    constexpr float vertices[] =
//    {
//        // Position    // UV
//
//        0.0f, 1.0f,     0.0f, 1.0f,
//        1.0f, 0.0f,     1.0f, 0.0f,
//        0.0f, 0.0f,     0.0f, 0.0f,
//
//        0.0f, 1.0f,     0.0f, 1.0f,
//        1.0f, 1.0f,     1.0f, 1.0f,
//        1.0f, 0.0f,     1.0f, 0.0f
//    };
//
//    glGenVertexArrays(1, &m_spriteVAO);
//    glGenBuffers(1, &m_spriteVBO);
//
//    glBindVertexArray(m_spriteVAO);
//
//    glBindBuffer(GL_ARRAY_BUFFER, m_spriteVBO);
//
//    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
//
//    glEnableVertexAttribArray(0);
//
//    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
//
//    glBindVertexArray(0);
//    glBindBuffer(GL_ARRAY_BUFFER, 0);
//}

//void engine::OpenGLRenderer::cleanSpriteRenderData()
//{
//    if (m_spriteVAO != 0)
//    {
//        glDeleteVertexArrays(1, &m_spriteVAO);
//        m_spriteVAO = 0;
//    }
//
//    if (m_spriteVBO != 0)
//    {
//        glDeleteBuffers(1, &m_spriteVBO);
//        m_spriteVBO = 0;
//    }
//
//    if (uiSpriteShader)
//    {
//        uiSpriteShader->clean();
//        uiSpriteShader.reset();
//    }
//}


void engine::OpenGLRenderer::renderCube()
{
    // initialize (if necessary)
    if (m_cubeVAO == 0)
    {
        float vertices[] = {
            // back face (z = -1)
             1.0f,  1.0f, -1.0f,  0.0f, 0.0f, -1.0f, 1.0f, 1.0f, // top-right
            -1.0f, -1.0f, -1.0f,  0.0f, 0.0f, -1.0f, 0.0f, 0.0f, // bottom-left
             1.0f, -1.0f, -1.0f,  0.0f, 0.0f, -1.0f, 1.0f, 0.0f, // bottom-right
            -1.0f, -1.0f, -1.0f,  0.0f, 0.0f, -1.0f, 0.0f, 0.0f, // bottom-left
             1.0f,  1.0f, -1.0f,  0.0f, 0.0f, -1.0f, 1.0f, 1.0f, // top-right
            -1.0f,  1.0f, -1.0f,  0.0f, 0.0f, -1.0f, 0.0f, 1.0f, // top-left

            // front face (z = 1)
             1.0f, -1.0f,  1.0f,  0.0f, 0.0f, 1.0f, 1.0f, 0.0f,
            -1.0f, -1.0f,  1.0f,  0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
             1.0f,  1.0f,  1.0f,  0.0f, 0.0f, 1.0f, 1.0f, 1.0f,
            -1.0f, -1.0f,  1.0f,  0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
            -1.0f,  1.0f,  1.0f,  0.0f, 0.0f, 1.0f, 0.0f, 1.0f,
             1.0f,  1.0f,  1.0f,  0.0f, 0.0f, 1.0f, 1.0f, 1.0f,

             // left face (x = -1)
             -1.0f, -1.0f, -1.0f, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f,
             -1.0f,  1.0f, -1.0f, -1.0f, 0.0f, 0.0f, 1.0f, 1.0f,
             -1.0f, -1.0f,  1.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             -1.0f,  1.0f, -1.0f, -1.0f, 0.0f, 0.0f, 1.0f, 1.0f,
             -1.0f,  1.0f,  1.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f,
             -1.0f, -1.0f,  1.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f,

             // right face (x = 1)
            1.0f, -1.0f, -1.0f,  1.0f, 0.0f, 0.0f, 0.0f, 1.0f,
            1.0f,  -1.0f,  1.0f,  1.0f, 0.0f, 0.0f, 1.0f, 0.0f,
            1.0f, 1.0f,  1.0f,  1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
            1.0f,  1.0f,  1.0f,  1.0f, 0.0f, 0.0f, 1.0f, 0.0f,
            1.0f, 1.0f, -1.0f,  1.0f, 0.0f, 0.0f, 0.0f, 1.0f,
            1.0f,  -1.0f, -1.0f,  1.0f, 0.0f, 0.0f, 1.0f, 1.0f,

            // bottom face (y = -1)
             1.0f, -1.0f,  1.0f,  0.0f, -1.0f, 0.0f, 1.0f, 0.0f,
             1.0f, -1.0f, -1.0f,  0.0f, -1.0f, 0.0f, 1.0f, 1.0f,
            -1.0f, -1.0f,  1.0f,  0.0f, -1.0f, 0.0f, 0.0f, 0.0f,
             1.0f, -1.0f, -1.0f,  0.0f, -1.0f, 0.0f, 1.0f, 1.0f,
            -1.0f, -1.0f, -1.0f,  0.0f, -1.0f, 0.0f, 0.0f, 1.0f,
            -1.0f, -1.0f,  1.0f,  0.0f, -1.0f, 0.0f, 0.0f, 0.0f,

            // top face (y = 1)
             1.0f,  1.0f, -1.0f,  0.0f, 1.0f, 0.0f, 1.0f, 1.0f,
             1.0f,  1.0f,  1.0f,  0.0f, 1.0f, 0.0f, 1.0f, 0.0f,
            -1.0f,  1.0f, -1.0f,  0.0f, 1.0f, 0.0f, 0.0f, 1.0f,
             1.0f,  1.0f,  1.0f,  0.0f, 1.0f, 0.0f, 1.0f, 0.0f,
            -1.0f,  1.0f,  1.0f,  0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
            -1.0f,  1.0f, -1.0f,  0.0f, 1.0f, 0.0f, 0.0f, 1.0f
        };


        glGenVertexArrays(1, &m_cubeVAO);
        glGenBuffers(1, &m_cubeVBO);
        // fill buffer
        glBindBuffer(GL_ARRAY_BUFFER, m_cubeVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        // link vertex attributes
        glBindVertexArray(m_cubeVAO);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);
    }

    // Send to GPU
    glBindVertexArray(m_cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);
}

void engine::OpenGLRenderer::renderQuad()
{
    if (m_quadVAO == 0)
    {
        float quadVertices[] = {
            // positions        // texture Coords
            -1.0f,  1.0f, 0.0f, 0.0f, 1.0f,
            -1.0f, -1.0f, 0.0f, 0.0f, 0.0f,
             1.0f,  1.0f, 0.0f, 1.0f, 1.0f,
             1.0f, -1.0f, 0.0f, 1.0f, 0.0f,
        };
        // setup plane VAO
        glGenVertexArrays(1, &m_quadVAO);
        glGenBuffers(1, &m_quadVBO);
        glBindVertexArray(m_quadVAO);
        glBindBuffer(GL_ARRAY_BUFFER, m_quadVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), &quadVertices, GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
    }

    // Send to GPU
    glBindVertexArray(m_quadVAO);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBindVertexArray(0);
}

void engine::OpenGLRenderer::renderSphere()
{
    if (m_sphereVAO == 0)
    {
        glGenVertexArrays(1, &m_sphereVAO);

        unsigned int vbo, ebo;
        glGenBuffers(1, &vbo);
        glGenBuffers(1, &ebo);

        std::vector<glm::vec3> positions;
        std::vector<glm::vec2> uv;
        std::vector<glm::vec3> normals;
        std::vector<unsigned int> indices;

        const unsigned int X_SEGMENTS = 64;
        const unsigned int Y_SEGMENTS = 64;
        for (unsigned int x = 0; x <= X_SEGMENTS; ++x)
        {
            for (unsigned int y = 0; y <= Y_SEGMENTS; ++y)
            {
                float xSegment = (float)x / (float)X_SEGMENTS;
                float ySegment = (float)y / (float)Y_SEGMENTS;
                float xPos = std::cos(xSegment * 2.0f * constants::PI) * std::sin(ySegment * constants::PI);
                float yPos = std::cos(ySegment * constants::PI);
                float zPos = std::sin(xSegment * 2.0f * constants::PI) * std::sin(ySegment * constants::PI);

                positions.push_back(glm::vec3(xPos, yPos, zPos));
                uv.push_back(glm::vec2(xSegment, ySegment));
                normals.push_back(glm::vec3(xPos, yPos, zPos));
            }
        }

        bool oddRow = false;
        for (unsigned int y = 0; y < Y_SEGMENTS; ++y)
        {
            if (!oddRow) // even rows: y == 0, y == 2; and so on
            {
                for (unsigned int x = 0; x <= X_SEGMENTS; ++x)
                {
                    indices.push_back(y * (X_SEGMENTS + 1) + x);
                    indices.push_back((y + 1) * (X_SEGMENTS + 1) + x);
                }
            }
            else
            {
                for (int x = X_SEGMENTS; x >= 0; --x)
                {
                    indices.push_back((y + 1) * (X_SEGMENTS + 1) + x);
                    indices.push_back(y * (X_SEGMENTS + 1) + x);
                }
            }
            oddRow = !oddRow;
        }
        m_indexCount = static_cast<GLsizei>(indices.size());

        std::vector<float> data;
        for (unsigned int i = 0; i < positions.size(); ++i)
        {
            data.push_back(positions[i].x);
            data.push_back(positions[i].y);
            data.push_back(positions[i].z);
            if (normals.size() > 0)
            {
                data.push_back(normals[i].x);
                data.push_back(normals[i].y);
                data.push_back(normals[i].z);
            }
            if (uv.size() > 0)
            {
                data.push_back(uv[i].x);
                data.push_back(uv[i].y);
            }
        }
        glBindVertexArray(m_sphereVAO);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), &data[0], GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), &indices[0], GL_STATIC_DRAW);
        unsigned int stride = (3 + 2 + 3) * sizeof(float);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
    }

    // Send to GPU
    glBindVertexArray(m_sphereVAO);
    glDrawElements(GL_TRIANGLE_STRIP, m_indexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void engine::OpenGLRenderer::clean()
{
    Renderer::clean();
    
    logger.info("Cleaning up OpenGLRenderer base resources");

    // delete framebuffers
    if (m_depthMapFramebuffer) glDeleteFramebuffers(1, &m_depthMapFramebuffer);
    if (m_colorFramebuffer) glDeleteFramebuffers(1, &m_colorFramebuffer);

    // delete textures
    if (m_textureDepthMapBuffer) glDeleteTextures(1, &m_textureDepthMapBuffer);
    if (m_textureColorBuffer) glDeleteTextures(1, &m_textureColorBuffer);

    // delete renderbuffer
    if (m_rbo) glDeleteRenderbuffers(1, &m_rbo);


    // delete cube VAO/VBO
    if (m_cubeVAO) glDeleteVertexArrays(1, &m_cubeVAO);
    if (m_cubeVBO) glDeleteBuffers(1, &m_cubeVBO);

    // delete quad VAO/VBO
    if (m_quadVAO) glDeleteVertexArrays(1, &m_quadVAO);
    if (m_quadVBO) glDeleteBuffers(1, &m_quadVBO);

    // delete sphere VAO/VBO/IBO
    if (m_sphereVAO) glDeleteVertexArrays(1, &m_sphereVAO);
}

engine::OpenGLRenderer::~OpenGLRenderer()
{
    logger.trace("OpenGLRenderer base destructor called");

    // TODO delete mesh resources here
}