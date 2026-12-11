#pragma once

#include "../misc/noncopyable.h"
#include "../common_defines.h"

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

    // Agnostic texture format
    enum class TextureFormat
    {
        Unknown = 0,
        R8,
        RGB8,
        RGBA8
    };


    struct TextureDataNew final
    {
        int width{};
        int height{};
        int channels{};
        TextureFormat format{ TextureFormat::Unknown };

        TextureFlags flags{ TextureFlag_None };

        std::vector<unsigned char> pixels;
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
        //Texture(GLuint id, const TextureSlot& type, const std::string& path);
        Texture(const TextureSlot& type, const std::string& path, const TextureDataNew& textureData);
		~Texture() = default;


        

        // override a little NonCopyableButMovable
        Texture(Texture&&) = default;





        void setGPUResource(std::shared_ptr<TextureGPUResource> resource) { m_gpuResource = resource; }
        std::shared_ptr<TextureGPUResource> getGPUResource() const { return m_gpuResource; }



        const TextureDataNew& getTextureData() const { return m_textureData; }

        const bool isLoaded() const { return m_isLoaded; }
        void setIsLoaded(bool value) { m_isLoaded = value; }

        const bool needsUpload() const { return m_needsUpload; }
        void setNeedsUpload(bool value) { m_needsUpload = value; }

        const TextureSlot getType() const { return m_type; }
        void setType(const TextureSlot value) { m_type = value; }

        const std::string getPath() const { return m_path; }
        

        const Color& getColor() const { return m_color; }
        void setColor(const Color& value) { m_color = value; }

    private:
        TextureSlot m_type{};
        std::string m_path{};
        Color m_color{};
        int m_thumbnailLevel{};   // chosen mipmap level for thumbnails
        


        bool m_isLoaded{ false };
        bool m_needsUpload{ true }; // really needed ?



        // GPU resource (abstract)
        std::shared_ptr<TextureGPUResource> m_gpuResource{};

        TextureDataNew m_textureData;
    };
}
