#include "../../include/textures/texture.h"

#include "../../include/common_defines.h"

#include "../../include/backends/opengl/opengl_texture_gpu_resource.h"


//engine::Texture::Texture()
//{
//    //logger.trace("Texture constructor called");
//}

engine::Texture::Texture(const TextureSlot& type, const std::string& path, const TextureData& textureData)
    : m_type(type), m_path(path), m_textureData(textureData)
{
}

const bool engine::Texture::needsUpload() const
{
    return m_gpuResource == nullptr;
}

const bool engine::Texture::isLoaded() const
{
    return !m_textureData.pixels.empty();
}

//engine::Texture::~Texture()
//{
//    // destructor called many many times, don't know why
//    //logger.trace("Texture destructor called");
//
//    // static methods so shouldn't clean anything here
//    //engine::TextureManager::textureIDCache.clear();
//    //engine::TextureManager::textureDataCache.clear();
//    //engine::TextureManager::textureCache.clear();
//}