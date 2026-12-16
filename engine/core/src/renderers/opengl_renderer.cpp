#include "../../include/renderers/opengl_renderer.h"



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
    outlineColorShader = std::make_unique<OpenGLShader>("outline");
    outlineColorShader->init("shaders/debug/stencil_testing.vert", "shaders/debug/stencil_testing.frag");

    // Bloom shaders
    bloomBrightExtractionShader = std::make_unique<OpenGLShader>("brightExtraction");
    bloomBrightExtractionShader->init("shaders/postfx/bloom_bright_extraction.vert", "shaders/postfx/bloom_bright_extraction.frag");

    bloomBlurShader = std::make_unique<OpenGLShader>("bloomBlur");
    bloomBlurShader->init("shaders/postfx/bloom_blur.vert", "shaders/postfx/bloom_blur.frag");

    bloomFinalShader = std::make_unique<OpenGLShader>("bloomFinal");
    bloomFinalShader->init("shaders/postfx/bloom_combine_final.vert", "shaders/postfx/bloom_combine_final.frag");

    Renderer::loadShaders();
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

        auto resource = std::dynamic_pointer_cast<OpenGLTextureGPUResource>(gpuResource);
        if (!resource)
        {
            logger.error("Texture '{}' GPU resource is not OpenGLTextureGPUResource", tex->getPath());
            return false;
        }

        // If no texture, mark false and continue (don’t change unit).
        if (resource->textureID == 0)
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
        glBindTexture(GL_TEXTURE_2D, resource->textureID);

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
        std::shared_ptr<OpenGLTextureGPUResource> resource = std::dynamic_pointer_cast<OpenGLTextureGPUResource>(tex->getGPUResource());
        if (!resource)
            return;

        if (resource->textureID == 0)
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

    auto resource = std::dynamic_pointer_cast<OpenGLMeshGPUResource>(mesh.getGPUResource());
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


        bool wasFaceCullingEnabled = RenderState::isFaceCullingEnabled();

        // disable face culling for transparent primitives (to see back faces)
        if (type == ShaderType::PBR)
        {
            if (material->isTransparent() || material->hasTransmission())
                RenderState::disableFaceCulling();
        }

        glDrawElements(GL_TRIANGLES, mesh.getIndexCount(), GL_UNSIGNED_INT, 0);
        OpenGLDebug::checkGLError("glDrawArrays.mesh");

        // re enable face culling for transparent primitives if face culling was enabled
        if (wasFaceCullingEnabled)
            RenderState::enableFaceCulling();
        else
            RenderState::disableFaceCulling();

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
        RenderState::setOpaque();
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

    auto resource = std::dynamic_pointer_cast<OpenGLMeshGPUResource>(primitive.getGPUResource());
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

    bool wasFaceCullingEnabled = RenderState::isFaceCullingEnabled();

    // disable face culling for transparent primitives (to see back faces)
    if (material->isTransparent() || material->hasTransmission())
        RenderState::disableFaceCulling();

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
        RenderState::enableFaceCulling();
    else
        RenderState::disableFaceCulling();

    glBindVertexArray(0);
    OpenGLDebug::checkGLError("glBindVertexArray.primitive");

    if (material && (type == ShaderType::BlinnPhong || type == ShaderType::PBR))
    {
        unbindShaderTextures(material->getTextures()); // Unbind textures to prevent OpenGL state retention
        OpenGLDebug::checkGLError("Unbind.primitive");
    }

    // restore opacity defaults
    RenderState::setOpaque();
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

    auto resource = std::dynamic_pointer_cast<OpenGLParticleGPUResource>(primitive.getGPUResource());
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

    RenderState::disableDepthMask();
    RenderState::enableBlending();
    RenderState::setBlendFunc(GL_SRC_ALPHA, GL_ONE);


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
        auto gpu = std::dynamic_pointer_cast<OpenGLParticleGPUResource>(primitive.getGPUResource());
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

    RenderState::setDepthWrite(true);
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

    auto resource = std::dynamic_pointer_cast<OpenGLTerrainGPUResource>(primitive.getGPUResource());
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

        std::shared_ptr<OpenGLTextureGPUResource> heightTextureResource = std::dynamic_pointer_cast<OpenGLTextureGPUResource>(heightTexture->getGPUResource());
        if (!heightTextureResource)
            return;


        if (heightTexture && heightTextureResource->textureID > 0)
        {
            shader->setInt("materialHeight.texture_height", heightTextureResource->textureID);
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


    // render the terrain
    glBindVertexArray(resource->vao);
    OpenGLDebug::checkGLError("glBindVertexArray.terrain");

    glDrawArrays(GL_PATCHES, 0, static_cast<GLsizei>(primitive.getVerticeCount()));
    OpenGLDebug::checkGLError("glDrawArrays.terrain");

    glBindVertexArray(0);
    OpenGLDebug::checkGLError("glBindVertexArray.terrain");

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
    auto gpu = std::dynamic_pointer_cast<OpenGLParticleGPUResource>(particleSystem.getGPUResource());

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
    // Already uploaded?
    if (terrain.getGPUResource() != nullptr)
    {
        return;
    }

    auto resource = std::make_shared<OpenGLTerrainGPUResource>();

    glGenVertexArrays(1, &resource->vao);
    glGenBuffers(1, &resource->vbo);

    glBindVertexArray(resource->vao);

    const TerrainRenderData& renderData = terrain.getRenderData();

    glBindBuffer(GL_ARRAY_BUFFER, resource->vbo);
    glBufferData(GL_ARRAY_BUFFER, renderData.vertices.size() * sizeof(Vertex), renderData.vertices.data(), GL_STATIC_DRAW);

    setupVertexLayout(true, false);

    glPatchParameteri(GL_PATCH_VERTICES, TERRAIN_TESSELLATION_PATCH_COUNT);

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

//std::shared_ptr<engine::TextureGPUResource> engine::OpenGLRenderer::uploadTexture(const engine::TextureData& textureData)
//{
//    if (textureData.pixels.empty() && textureData.ktxTexture == nullptr)
//    {
//        logger.error("OpenGLRenderer uploadTexture failed (no texture data).");
//        return nullptr;
//    }
//
//    GLuint textureID{};
//
//    const bool srgb = hasFlag(textureData.flags, TextureFlag_sRGB);
//    const bool generateMipmaps = hasFlag(textureData.flags, TextureFlag_GenerateMipmaps);
//    const bool shouldRepeat = hasFlag(textureData.flags, TextureFlag_RepeatTexture);
//
//    
//
//    if (textureData.ktxTexture)
//    {
//        GLenum target{};
//        GLenum glerror{};
//
//        KTX_error_code result = ktxTexture_GLUpload(textureData.ktxTexture, &textureID, &target, &glerror);
//
//        if (result != KTX_SUCCESS)
//        {
//            logger.error("Failed to upload KTX texture: {}", ktxErrorString(result));
//            return nullptr;
//        }
//
//        glBindTexture(target, textureID);
//    }
//    else
//    {
//        glGenTextures(1, &textureID);
//        glBindTexture(GL_TEXTURE_2D, textureID);
//    }
//
//
//    if (textureID == 0)
//    {
//        logger.error("OpenGLRenderer uploadTexture failed (glGenTextures).");
//        return nullptr;
//    }
//
//
//
//    GLenum externalFormat{};
//    GLenum internalFormat{};
//
//    switch (textureData.format)
//    {
//    case TextureFormat::R8:
//        externalFormat = GL_RED;
//        internalFormat = GL_R8;
//        break;
//
//    case TextureFormat::RGB8:
//        externalFormat = GL_RGB;
//        internalFormat = srgb ? GL_SRGB8 : GL_RGB8;
//        break;
//
//    case TextureFormat::RGBA8:
//        externalFormat = GL_RGBA;
//        internalFormat = srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8;
//        break;
//
//    default:
//        logger.error("OpenGLRenderer uploadTexture failed (Unsupported texture format).");
//        glDeleteTextures(1, &textureID);
//        return nullptr;
//    }
//
//
//    // texture repeat
//    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, shouldRepeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
//    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, shouldRepeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
//
//    // texture filtering
//    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
//    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, generateMipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
//
//    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, textureData.width, textureData.height, 0, externalFormat, GL_UNSIGNED_BYTE, textureData.pixels.data());
//
//    // texture mipmaps
//    if (generateMipmaps)
//    {
//        glGenerateMipmap(GL_TEXTURE_2D);
//
//        const int fullLevelCount = 1 + static_cast<int>(std::floor(std::log2(static_cast<float>(std::max(textureData.width, textureData.height)))));
//        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, fullLevelCount - 1);
//    }
//    else
//    {
//        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
//    }
//
//    // Compute thumbnail mip level (target thumbnail size = 64x64)
//    int level = 0;
//    int w = textureData.width;
//
//    while (w > TARGET_THUMB_SIZE)
//    {
//        w >>= 1;   // divide by 2
//        level++;
//    }
//
//    ubyte thumbnailLevel = level;
//
//
//#ifdef _DEBUG
//    if (glGetError() != GL_NO_ERROR)
//    {
//        logger.warn("OpenGLRenderer uploadTexture failed (OpenGL error after texture upload ({}x{}).", textureData.width, textureData.height);
//    }
//#endif
//
//    glBindTexture(GL_TEXTURE_2D, 0);
//
//    auto resource = std::make_shared<OpenGLTextureGPUResource>();
//    resource->textureID = textureID;
//    resource->thumbnailLevel = thumbnailLevel;
//
//    return resource;
//}

std::shared_ptr<engine::TextureGPUResource> engine::OpenGLRenderer::uploadTexture(const engine::TextureData& textureData)
{
    if (textureData.pixels.empty() && textureData.ktxTexture == nullptr)
    {
        logger.error("OpenGLRenderer uploadTexture failed (no texture data).");
        return nullptr;
    }

    const bool srgb = hasFlag(textureData.flags, TextureFlag_sRGB);
    const bool generateMipmaps = hasFlag(textureData.flags, TextureFlag_GenerateMipmaps);
    const bool shouldRepeat = hasFlag(textureData.flags, TextureFlag_RepeatTexture);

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

        auto resource = std::make_shared<OpenGLTextureGPUResource>();
        resource->textureID = textureID;
        resource->thumbnailLevel = static_cast<ubyte>(level);

        return resource;
    }

    //
    // Standard image upload path (png/jpg/tga/etc.)
    //
    glGenTextures(1, &textureID);

    if (textureID == 0)
    {
        logger.error("OpenGLRenderer upload RAW texture failed (glGenTextures).");
        return nullptr;
    }

    glBindTexture(GL_TEXTURE_2D, textureID);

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

    // texture wrapping and repeating
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, shouldRepeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, shouldRepeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);

    // texture filtering
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, generateMipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);

    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, textureData.width, textureData.height, 0, externalFormat, GL_UNSIGNED_BYTE, textureData.pixels.data());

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

    auto resource = std::make_shared<OpenGLTextureGPUResource>();
    resource->textureID = textureID;
    resource->thumbnailLevel = static_cast<ubyte>(level);

    return resource;
}

GLuint engine::OpenGLRenderer::loadMTexture()
{
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 64, 64, 0, GL_RGBA, GL_FLOAT, LTC1);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glBindTexture(GL_TEXTURE_2D, 0);

    return texture;
}

GLuint engine::OpenGLRenderer::loadLUTTexture()
{
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 64, 64, 0, GL_RGBA, GL_FLOAT, LTC2);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glBindTexture(GL_TEXTURE_2D, 0);

    return texture;
}

engine::OpenGLRenderer::~OpenGLRenderer()
{
    logger.trace("OpenGLRenderer base destructor called");

    // TODO delete mesh resources here
}