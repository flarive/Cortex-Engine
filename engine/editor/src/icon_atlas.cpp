#include "../include/icon_atlas.h"

#include "../../core/include/managers/texture_manager.h"

#include "../../core/include/singleton.h"

#include "../../core/include/backends/opengl/opengl_texture_gpu_resource.h"

bool engine::IconAtlas::load(const std::string& filePath, int atlasWidth, int atlasHeight)
{
    m_atlasWidth = atlasWidth;
    m_atlasHeight = atlasHeight;
    
    SceneSettings& sceneSettings = engine::Singleton::getInstance()->sceneSettings();
  
    if (sceneSettings.method == RenderMethod::PBR)
    {
        // You only need TextureFlag_InvertY in your Blinn‑Phong path because that shader samples textures in a different UV convention than your PBR renderer.
        // Your PBR pipeline already assumes OpenGL’s native texture origin(bottom‑left), while your Blinn‑Phong path assumes a top‑left origin(DirectX / image‑editor convention).
        m_atlasTexture = TextureManager::loadTexture(filePath.c_str(), TextureSlot::Diffuse, TextureFlag_InvertY);
    }
    else
    {
        m_atlasTexture = TextureManager::loadTexture(filePath.c_str(), TextureSlot::Diffuse);
    }

    return true;
}

GLuint engine::IconAtlas::getTextureID() const
{
    auto resource = m_atlasTexture->getGPUResource();
    if (!resource)
        return 0;

    // hard coded openGL here ?????????????
    auto resource2 = std::static_pointer_cast<OpenGLTextureGPUResource>(resource);
    if (resource2)
    {
        return resource2->getTextureID();
    }

    return 0;
}

bool engine::IconAtlas::isAtlasLoaded() const
{
    return m_atlasTexture->isLoaded();
}

bool engine::IconAtlas::isAtlasUploaded() const
{
    auto resource = m_atlasTexture->getGPUResource();
    if (resource)
        return true;

    return false;
}

void engine::IconAtlas::registerIcon(unsigned int iconEnum, int x, int y, int w, int h)
{
    IconInfo info;
    info.x = x;
    info.y = y;
    info.w = w;
    info.h = h;

    m_iconInfos[iconEnum] = info;
}

void engine::IconAtlas::generateUVs()
{
    m_uvs.clear();

    for (auto& kv : m_iconInfos)
    {
        unsigned int icon = kv.first;
        const IconInfo& info = kv.second;

        IconUV uv;
        uv.uv0 = ImVec2(
            float(info.x) / m_atlasWidth,
            float(info.y) / m_atlasHeight
        );
        uv.uv1 = ImVec2(
            float(info.x + info.w) / m_atlasWidth,
            float(info.y + info.h) / m_atlasHeight
        );

        m_uvs[icon] = uv;
    }
}

const engine::IconUV& engine::IconAtlas::getUV(unsigned int iconEnum) const
{
    return m_uvs.at(iconEnum);
}
