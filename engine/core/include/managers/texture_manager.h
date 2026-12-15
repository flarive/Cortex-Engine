#pragma once

#include "../common_defines.h"

#include "../textures/texture.h"

#include "ktx.h"

#include <future>
#include <unordered_map>
#include <mutex>
#include <queue>
#include <optional>

namespace engine
{
    enum class TextureSourceType {
        Unknown = 0,
        RawPixels = 1,   // SOIL, PNG, JPG, DDS
        KTXTexture = 2   // KTX1 / KTX2
    };

    struct TexturePayload final {
        TextureSourceType type;

        TextureSlot slot{ TextureSlot::Unknown };

        TextureFlags flags { TextureFlag_None };

        // Raw pixels (SOIL)
        unsigned char* rawData;

        // KTX texture object
        ktxTexture* ktxData;

        int width;
        int height;
        int components;

        bool isValid() const { return type != TextureSourceType::Unknown; }
    };


 
    struct TextureLoadResult final {
        std::future<TexturePayload> future;
        bool ready = false;
        TexturePayload result;
    };

    
    struct TextureUploadResult final {
        GLuint textureID;
        int width;
        int height;
        int nbComponents;
        ubyte thumbnailLevel;
    };

    struct AsyncTextureLoadResult final
    {
        std::future<TexturePayload> future;
        bool uploaded{ false };

        // multiple callback support
        std::vector<std::function<void(const std::string&, std::shared_ptr<Texture>)>> callbacks;
    };

    struct CubemapFaceData final
    {
        int width{};
        int height{};
        int channels{};

        std::vector<unsigned char> pixels;
    };

    struct CubemapPayload final
    {
        std::vector<CubemapFaceData> faces;
    };


    namespace TextureManagerInternal {
        extern std::mutex asyncLoadingTextureCacheMutex;
        extern std::unordered_map<std::string, AsyncTextureLoadResult> asyncLoadingTextureCache; // key must be the texture full absolute path
        
        extern std::mutex textureCacheMutex;
        extern std::unordered_map<std::string, std::shared_ptr<Texture>> textureCache; // key must be the texture full absolute path
    }


    const int TARGET_THUMB_SIZE = 32;

    /// <summary>
    /// TextureManager is a static manager for the moment
    /// </summary>
    class TextureManager final
	{
	public:
        // Synchronous texture loading (shouldn't be used anymore, prefer loadTextureAsync)
        static std::shared_ptr<Texture> loadTexture(const std::string& path, const TextureSlot& type, TextureFlags flags = TextureFlag_None);
        


        

        // Asynchronous textures loading (recommended)
        static void requestLoadTextureAsync(TextureSlot slot, const std::string& path, TextureFlags flags = TextureFlag_None, std::function<void(const std::string&, std::shared_ptr<Texture>)> callback = nullptr);
        static void processLoadTexturesAsync();
        
        
        // shoud be moved to renderer
        //static GLuint createSolidColorTexture(unsigned char r, unsigned char g, unsigned char b, unsigned char a);
        //static GLuint loadCubemap(const std::vector<std::string>& faces);
        static CubemapPayload loadCubemap(const std::vector<std::string>& paths);
        static GLuint loadHDRImage(const std::string& path, bool alpha = false, TextureFlags flags = TextureFlag_RepeatTexture);



        static TexturePayload loadTextureFromFile(const std::string& path, const TextureSlot& slot, TextureFlags flags = TextureFlag_None);

        static TextureData loadTextureFromMemory(const unsigned char* data, size_t size, const char* path, TextureFlags flags = TextureFlag_RepeatTexture | TextureFlag_GenerateMipmaps);
        static TextureData loadUncompressedTexture(const unsigned char* data, unsigned int width, unsigned int height, TextureFlags flags = TextureFlag_RepeatTexture | TextureFlag_GenerateMipmaps);

        
        // do not delete !!!! move it !
        //static void checkTextureIsValid(GLuint textureID);
        

        static const std::shared_ptr<Texture> getTextureFromCache(const std::string& path);
        

    private:
        static void flipImageVertically2(unsigned char* data, int width, int height, int nrComponents);

        static const TextureFormat getTextureFormat(int channels);

        static bool isNormalMap(const std::string& filename);
        static bool isHeightMap(const std::string& filename);

        static bool isCompressedFile(const std::string& filename);
        static bool isDDSFile(const std::string& filename);
        static bool isKTXFile(const std::string& filename);
        static bool isKTX2File(const std::string& filename);
	};
}