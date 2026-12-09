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
        //GLuint id{}; // TO REMOVE !!!!!!!!!!!!!!!!
        TextureSlot type{};
        std::string path{};
        Color color{};
        int thumbnailLevel{};   // chosen mipmap level for thumbnails
        
        

		Texture() = default;
        Texture(GLuint id, const TextureSlot& type, const std::string& path);
		~Texture() = default;


        

        // override a little NonCopyableButMovable
        Texture(Texture&&) = default;



        void setWidth(int width) { m_width = width; }
        void setHeight(int height) { m_height = height; }
        void setNrComponents(int nrComponents) { m_nrComponents = nrComponents; }

        const int getWidth() const { return m_width; }
        const int getHeight() const { return m_height; }
        const int getNrComponents() const { return m_nrComponents; }

        void setGPUResource(std::shared_ptr<TextureGPUResource> resource) { m_gpuResource = resource; }
        std::shared_ptr<TextureGPUResource> getGPUResource() const { return m_gpuResource; }


    private:
        
        int m_width{};
        int m_height{};
        int m_nrComponents{};

        // GPU resource (abstract)
        std::shared_ptr<TextureGPUResource> m_gpuResource{};
    };
}
