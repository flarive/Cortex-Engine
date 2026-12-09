#include "../../include/materials/material.h"

#include "../../include/managers/texture_manager.h"

#include "../../include/managers/filesystem_manager.h"

#include <format>

using fsm = engine::FileSystemManager;


// BlinnPhong with textures/PBR with no combined textures ctor
engine::Material::Material(const std::string& diffuseTexPath, const std::string& normalTexPath, const std::string& heightTexPath, const std::string& emissiveTexPath, const std::string& opacityTexPath)
    : m_diffuseTexPath(fsm::getFullPath(diffuseTexPath)), m_normalTexPath(fsm::getFullPath(normalTexPath)), m_heightTexPath(fsm::getFullPath(heightTexPath)), m_emissiveTexPath(fsm::getFullPath(emissiveTexPath)), m_opacityTexPath(opacityTexPath)
{
}

// PBR with combined textures ctor
engine::Material::Material(CombinedTexture mode, const std::string& diffuseTexPath, const std::string& normalTexPath, const std::string& heightTexPath, const std::string& emissiveTexPath, const std::string& opacityTexPath)
    : m_diffuseTexPath(fsm::getFullPath(diffuseTexPath)), m_normalTexPath(fsm::getFullPath(normalTexPath)), m_heightTexPath(fsm::getFullPath(heightTexPath)), m_emissiveTexPath(fsm::getFullPath(emissiveTexPath)), m_opacityTexPath(opacityTexPath)
{
}

std::string_view engine::Material::getUniformSamplerName(TextureSlot type) const
{
    switch (type)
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

void engine::Material::setCubeMapTexs(const std::vector<std::string>& faces)
{
    m_cubemapTextures = faces;
}

bool engine::Material::isTransparent() const
{
    //// Smooth transparency (blending)
    //if (m_opacityIntensity < 1.0f)
    //    return true;

    // Opacity texture exists AND can produce alpha < 1
    if (hasOpacityMap())
    {
        return true;
        // If the opacity texture is used, transparency depends on intensity
        //if (m_opacityIntensity < 1.0f)
        //    return true;

        // If baseColorFactor.a < 1, also transparent
        //if (baseColorFactor.a < 1.0f)
        //    return true;
    }
    else
    {
        // Smooth transparency (blending)
        if (m_opacityIntensity < 1.0f)
            return true;
    }

    return false;
}

bool engine::Material::isAlphaCutout() const
{
    return m_alphaCutoffEnabled; // or opacityMode == MASK
}

void engine::Material::addTexture(std::shared_ptr<Texture> texture)
{
    if (!texture)
        return;

    m_textures.emplace_back(std::move(texture));
}

const std::shared_ptr<engine::Texture> engine::Material::getDiffuseTexture() const
{
    return engine::TextureManager::getTextureFromCache(m_diffuseTexPath);
}

const std::shared_ptr<engine::Texture> engine::Material::getNormalTexture() const
{
    return engine::TextureManager::getTextureFromCache(m_normalTexPath);
}

const std::shared_ptr<engine::Texture> engine::Material::getHeightTexture() const
{
    return engine::TextureManager::getTextureFromCache(m_heightTexPath);
}

const std::shared_ptr<engine::Texture> engine::Material::getEmissiveTexture() const
{
    return engine::TextureManager::getTextureFromCache(m_emissiveTexPath);
}

const std::shared_ptr<engine::Texture> engine::Material::getOpacityTexture() const
{
    return engine::TextureManager::getTextureFromCache(m_opacityTexPath);
}