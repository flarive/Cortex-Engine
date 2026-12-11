#include "../../include/textures/texture.h"

#include "../../include/common_defines.h"

#include "../../include/backends/opengl/opengl_texture_gpu_resource.h"


//engine::Texture::Texture()
//{
//    //logger.trace("Texture constructor called");
//}

//engine::Texture::Texture(GLuint id, const TextureSlot& type, const std::string& path)
//    : m_type(type), m_path(path)
//{
//    //logger.trace("Texture constructor called");
//
//    // temp !!!!!!!!!!!!!!!!!!!!! OpenGLTextureGPUResource should not be used here !!!!!!!!!!!!!!!!!!!!!!
//    auto resource = std::make_shared<OpenGLTextureGPUResource>();
//    resource->textureID = id;
//
//    m_gpuResource = resource;
//}

engine::Texture::Texture(const TextureSlot& type, const std::string& path, const TextureDataNew& textureData)
    : m_type(type), m_path(path), m_textureData(textureData)
{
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

