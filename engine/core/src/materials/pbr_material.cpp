#include "../../include/materials/pbr_material.h"

#include "../../include/managers/filesystem_manager.h"
#include "../../include/managers/texture_manager.h"

using fsm = engine::FileSystemManager;

/// <summary>
/// PBR material with no textures, just a base color
/// </summary>
engine::PBRMaterial::PBRMaterial(const Color& baseColorFactor)
	: Material(), m_baseColorFactor(baseColorFactor)
{
}

/// <summary>
/// PBR material with no combined textures
/// </summary>
engine::PBRMaterial::PBRMaterial(const Color& baseColorFactor, const std::string& diffuseTexPath, const std::string& normalTexPath, const std::string& metallicTexPath, const std::string& roughnessTexPath, const std::string& aoTexPath, const std::string& heightTexPath, const std::string& emissiveTexPath, const std::string& opacityTexPath)
	: Material(diffuseTexPath, normalTexPath, heightTexPath, emissiveTexPath, opacityTexPath)
    , m_metallicTexPath(fsm::getFullPath(metallicTexPath))
    , m_roughnessTexPath(fsm::getFullPath(roughnessTexPath))
    , m_aoTexPath(fsm::getFullPath(aoTexPath))
    , m_baseColorFactor(baseColorFactor)
{
}

/// <summary>
/// PBR material with MR, ARM combined textures
/// </summary>
engine::PBRMaterial::PBRMaterial(CombinedTexture combinedTextureType, const Color& baseColorFactor, const std::string& diffuseTexPath, const std::string& normalTexPath, const std::string& rmOrArmTexPath, const std::string& aoTexPath, const std::string& heightTexPath, const std::string& emissiveTexPath, const std::string& opacityTexPath)
	: Material(combinedTextureType, diffuseTexPath, normalTexPath, heightTexPath, emissiveTexPath, opacityTexPath)
    , m_baseColorFactor(baseColorFactor)
{
    if (combinedTextureType == CombinedTexture::RM)
    {
        // packed Roughness/Metallic
        m_rmTexPath = rmOrArmTexPath;
        m_aoTexPath = aoTexPath;
    }
    else if (combinedTextureType == CombinedTexture::ARM)
    {
        // packed AO/Roughness/Metallic
        m_armTexPath = rmOrArmTexPath;
    }
}

bool engine::PBRMaterial::hasTextureMap()
{
	return hasDiffuseMap() || hasNormalMap() || hasMetallicMap() || hasRoughnessMap() || hasAoMap() || hasArmMap() || hasRmMap() || hasHeightMap() || hasEmissiveMap() || hasOpacityMap();
}

void engine::PBRMaterial::loadTextures()
{
    m_textures.clear();  // Prevent duplicates
    m_textures.reserve(8);

    // Load textures synchronously
    engine::TextureManager::loadTexture(m_diffuseTexPath, TextureSlot::Diffuse, TextureFlag_GenerateMipmaps | TextureFlag_RepeatTexture);
    engine::TextureManager::loadTexture(m_normalTexPath, TextureSlot::Normal, TextureFlag_GenerateMipmaps | TextureFlag_RepeatTexture);
    engine::TextureManager::loadTexture(m_metallicTexPath, TextureSlot::Metallic, TextureFlag_GenerateMipmaps | TextureFlag_RepeatTexture);
    engine::TextureManager::loadTexture(m_roughnessTexPath, TextureSlot::Roughness, TextureFlag_GenerateMipmaps | TextureFlag_RepeatTexture);
    engine::TextureManager::loadTexture(m_aoTexPath, TextureSlot::AO, TextureFlag_GenerateMipmaps | TextureFlag_RepeatTexture);
    engine::TextureManager::loadTexture(m_heightTexPath, TextureSlot::Height, TextureFlag_GenerateMipmaps | TextureFlag_RepeatTexture);
    engine::TextureManager::loadTexture(m_emissiveTexPath, TextureSlot::Emissive, TextureFlag_GenerateMipmaps | TextureFlag_RepeatTexture);
    engine::TextureManager::loadTexture(m_opacityTexPath, TextureSlot::Opacity, TextureFlag_GenerateMipmaps | TextureFlag_RepeatTexture);
    
    m_allTexturesLoaded = true;
}

void engine::PBRMaterial::loadTexturesAsync(TextureFlags flags, std::function<void(bool)> texturesLoadedCallback)
{
    m_textures.clear();
    m_textures.reserve(8);
    
    m_allTexturesLoaded = false;

    auto onTextureLoaded =
    [this, texturesLoadedCallback]
    (const std::string&, std::shared_ptr<Texture> texture)
        {
            if (!texture)
                return;

            addTexture(texture);

            m_allTexturesLoaded = checkAllTexturesLoaded();

            if (m_allTexturesLoaded && texturesLoadedCallback) {
                texturesLoadedCallback(true);
            }
        };

    auto requestTexture = [&](TextureSlot slot, const std::string& path, const TextureFlags flags)
        {
            if (path.empty())
                return;

            engine::TextureManager::requestLoadTextureAsync(slot, path, flags, onTextureLoaded);
        };

    requestTexture(TextureSlot::Diffuse, m_diffuseTexPath, flags);
    requestTexture(TextureSlot::Normal, m_normalTexPath, flags);

    if (hasArmMap())
    {
        // ao + roughness + metallic
        requestTexture(TextureSlot::ARM, m_armTexPath, flags);
    }
    else if (hasRmMap())
    {
        // roughness + metallic
        requestTexture(TextureSlot::RM, m_rmTexPath, flags);
        requestTexture(TextureSlot::AO, m_aoTexPath, flags);
    }
    else
    {
        // no combined textures
        requestTexture(TextureSlot::Metallic, m_metallicTexPath, flags);
        requestTexture(TextureSlot::Roughness, m_roughnessTexPath, flags);
        requestTexture(TextureSlot::AO, m_aoTexPath, flags);
    }

    requestTexture(TextureSlot::Height, m_heightTexPath, flags);
    requestTexture(TextureSlot::Emissive, m_emissiveTexPath, flags);
    requestTexture(TextureSlot::Opacity, m_opacityTexPath, flags);
}

bool engine::PBRMaterial::checkAllTexturesLoaded() const
{
    int expectedCount = 0;

    // Count expected textures based on material type
    if (hasDiffuseMap())  expectedCount++;
    if (hasNormalMap())   expectedCount++;

    if (hasArmMap()) {
        expectedCount++;
    }
    else if (hasRmMap()) {
        expectedCount++;
        if (hasAoMap())       expectedCount++;
    }
    else {
        if (hasMetallicMap()) expectedCount++;
        if (hasRoughnessMap()) expectedCount++;
        if (hasAoMap())       expectedCount++;
    }
    if (hasHeightMap())   expectedCount++;
    if (hasEmissiveMap()) expectedCount++;
    if (hasOpacityMap()) expectedCount++;


    // Now compare expected vs loaded
    return m_textures.size() == expectedCount;
}
