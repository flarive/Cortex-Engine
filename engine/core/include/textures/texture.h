#pragma once

#include "../misc/noncopyable.h"
#include "../common_defines.h"

#include <ktx.h>

#include "../backends/texture_gpu_resource.h"

namespace engine
{
    enum TextureFlags : uint32_t
    {
        TextureFlag_None = 0,
        TextureFlag_InvertY = 1 << 0,
        TextureFlag_GenerateMipmaps = 1 << 1,
        TextureFlag_RepeatTexture = 1 << 2,
        TextureFlag_GammaCorrect = 1 << 3,
        TextureFlag_sRGB = 1 << 4
    };

    // Backend agnostic texture format
    enum class TextureFormat
    {
        Unknown = 0,
        R8,
        RGB8,
        RGBA8
    };

    // Single Dynamic Range texture data
    struct TextureData final
    {
        int width{};
        int height{};
        int channels{};
        TextureFormat format{ TextureFormat::Unknown };

        TextureFlags flags{ TextureFlag_None };

        // raw pixels (jpg, png, tga...)
        std::vector<unsigned char> pixels;

        // ktx2 texture
        ktxTexture* ktxTexture{};
    };

    // High Dynamic Range texte data
    struct HDRTextureData final
    {
        int width{};
        int height{};
        int channels{};

        TextureFlags flags{ TextureFlag_None };

        std::vector<float> pixels;
    };



    inline TextureFlags operator|(TextureFlags a, TextureFlags b)
    {
        return static_cast<TextureFlags>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
    }

    inline TextureFlags operator&(TextureFlags a, TextureFlags b)
    {
        return static_cast<TextureFlags>(static_cast<uint32_t>(a) & static_cast<uint32_t>(b));
    }

    inline TextureFlags& operator|=(TextureFlags& a, TextureFlags b)
    {
        a = a | b;
        return a;
    }

    inline bool hasFlag(TextureFlags flags, TextureFlags flag)
    {
        return (flags & flag) != 0;
    }

    enum class TextureSlot : uint8_t
    {
        Unknown,
        Diffuse,
        Normal,
        AO,
        Roughness,
        Metallic,
        Height,
        Emissive,
        Opacity,
        Specular,
        ARM,
        RM
    };

    class Texture : private NonCopyableButMovable
    {
    public:
		Texture() = default;
        Texture(const TextureSlot& type, const std::string& path, const TextureData& textureData);
		~Texture() = default;
        

        // override a little NonCopyableButMovable
        Texture(Texture&&) = default;


        void setGPUResource(std::shared_ptr<TextureGPUResource> resource) { m_gpuResource = resource; }
        std::shared_ptr<TextureGPUResource> getGPUResource() const { return m_gpuResource; }



        const TextureData& getTextureData() const { return m_textureData; }

        const bool isLoaded() const;

        const bool needsUpload() const;

        const TextureSlot getType() const { return m_type; }
        void setType(const TextureSlot value) { m_type = value; }

        const std::string getPath() const { return m_path; }
        

        const Color& getColor() const { return m_color; }
        void setColor(const Color& value) { m_color = value; }

    private:
        TextureSlot m_type{};
        std::string m_path{};
        Color m_color{};

        // CPU geometry (API-independent geometry)
        TextureData m_textureData;

        // GPU resource (abstracted here)
        std::shared_ptr<TextureGPUResource> m_gpuResource{};
    };
}