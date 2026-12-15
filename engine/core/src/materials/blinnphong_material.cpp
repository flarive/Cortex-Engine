#include "../../include/materials/blinnphong_material.h"

#include "../../include/managers/filesystem_manager.h"
#include "../../include/managers/texture_manager.h"
#include "../../include/managers/log_manager.h"

using fsm = engine::FileSystemManager;

engine::BlinnPhongMaterial::BlinnPhongMaterial(const Color& ambientColor) 
	: Material()
    , m_ambientColor(ambientColor)
{
}

engine::BlinnPhongMaterial::BlinnPhongMaterial(const Color& ambientColor, const Color& diffuseColor, const Color& specularColor, float shininess) 
	: Material()
    , m_ambientColor(ambientColor)
    , m_diffuseColor(diffuseColor)
    , m_specularColor(specularColor)
    , m_shininess(shininess)
{
}

engine::BlinnPhongMaterial::BlinnPhongMaterial(const Color& ambientColor, const std::string& diffuseTexPath, const std::string& specularTexPath, 
	const std::string& normalTexPath, const std::string& heightTexPath, const std::string& emissiveTexPath, const std::string& opacityTexPath, float shininess)
	: Material(diffuseTexPath, normalTexPath, heightTexPath, emissiveTexPath, opacityTexPath)
    , m_specularTexPath(fsm::getFullPath(specularTexPath))
    , m_ambientColor(ambientColor)
    , m_shininess(shininess)
{
}

bool engine::BlinnPhongMaterial::hasTextureMap()
{
    return hasDiffuseMap() || hasSpecularMap() || hasNormalMap() || hasHeightMap() || hasEmissiveMap() || hasOpacityMap();
}

void engine::BlinnPhongMaterial::loadTextures()
{
    m_textures.clear();  // Prevent duplicates
    m_textures.reserve(6);
   
    // Load textures synchronously
    engine::TextureManager::loadTexture(m_diffuseTexPath, TextureSlot::Diffuse, TextureFlag_GenerateMipmaps | TextureFlag_RepeatTexture);
    engine::TextureManager::loadTexture(m_specularTexPath, TextureSlot::Specular, TextureFlag_GenerateMipmaps | TextureFlag_RepeatTexture);
    engine::TextureManager::loadTexture(m_normalTexPath, TextureSlot::Normal, TextureFlag_GenerateMipmaps | TextureFlag_RepeatTexture);
    engine::TextureManager::loadTexture(m_heightTexPath, TextureSlot::Height, TextureFlag_GenerateMipmaps | TextureFlag_RepeatTexture);
    engine::TextureManager::loadTexture(m_emissiveTexPath, TextureSlot::Emissive, TextureFlag_GenerateMipmaps | TextureFlag_RepeatTexture);
    engine::TextureManager::loadTexture(m_opacityTexPath, TextureSlot::Opacity, TextureFlag_GenerateMipmaps | TextureFlag_RepeatTexture);
    
    m_allTexturesLoaded = true;
}

void engine::BlinnPhongMaterial::loadTexturesAsync(TextureFlags flags, std::function<void(bool)> texturesLoadedCallback)
{
    m_textures.clear();
    m_textures.reserve(6);

    m_allTexturesLoaded = false;

    auto onTextureLoaded =
        [this, texturesLoadedCallback]
        (const std::string&, std::shared_ptr<Texture> texture)
        {
            if (!texture)
                return;

            logger.info("Material {} received texture {}", (void*)this, texture->getPath());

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
    requestTexture(TextureSlot::Specular, m_specularTexPath, flags);
    requestTexture(TextureSlot::Normal, m_normalTexPath, flags);
    requestTexture(TextureSlot::Height, m_heightTexPath, flags);
    requestTexture(TextureSlot::Emissive, m_emissiveTexPath, flags);
    requestTexture(TextureSlot::Opacity, m_opacityTexPath, flags);
}

bool engine::BlinnPhongMaterial::checkAllTexturesLoaded() const
{
    int expectedCount = 0;

    // Count expected textures based on material type
    if (hasDiffuseMap())  expectedCount++;
    if (hasSpecularMap()) expectedCount++;
    if (hasNormalMap())   expectedCount++;
    if (hasHeightMap())   expectedCount++;
    if (hasEmissiveMap()) expectedCount++;
    if (hasOpacityMap())  expectedCount++;

    // Now compare expected vs loaded
    return m_textures.size() == expectedCount;
}
