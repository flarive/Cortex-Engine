#pragma once

#include <unordered_map>
#include <vector>
#include <string>
#include <stdexcept>

#include "../../core/include/common_defines.h"

#include "../../core/include/textures/texture.h"


namespace engine
{
    struct IconUV final {
        ImVec2 uv0; // 0.0 - 0.1
        ImVec2 uv1; // 0.0 - 0.1
    };

    struct IconInfo final {
        int x;      // pixel position in atlas
        int y;
        int w;      // icon width
        int h;      // icon height
    };

    class IconAtlas final
    {
    public:
        bool load(const std::string& filePath, int atlasWidth, int atlasHeight);

        void registerIcon(unsigned int iconEnum,
            int x, int y,
            int w, int h);

        void generateUVs();

        const IconUV& getUV(unsigned int iconEnum) const;

        // If callers only need to access the Texture object, not share ownership, return a raw pointer
        Texture* getAtlasTexture() const { return m_atlasTexture.get(); }

        GLuint getTextureID() const;
        bool isAtlasLoaded() const;
        bool isAtlasUploaded() const;

    private:
        //GLuint m_textureID = 0;

        int m_atlasWidth = 0;
        int m_atlasHeight = 0;

        std::unordered_map<unsigned int, IconInfo> m_iconInfos;
        std::unordered_map<unsigned int, IconUV> m_uvs;

        std::shared_ptr<Texture> m_atlasTexture{};
    };

} // namespace engine
