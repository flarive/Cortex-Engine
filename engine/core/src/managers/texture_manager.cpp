#include "../../include/managers/texture_manager.h"

#include "../../include/managers/log_manager.h"
#include "../../include/managers/filesystem_manager.h"

#include "../../include/misc/ltc_matrix.h"

#include "../../include/textures/ktx_loader.h"


#include "SOIL2.h"

#include <iostream>
#include <functional>


namespace engine {
    namespace TextureManagerInternal {
        std::mutex asyncLoadingTextureCacheMutex;
        std::unordered_map<std::string, AsyncTextureLoadResult> asyncLoadingTextureCache; // key must be the texture full absolute path
        
        std::mutex textureCacheMutex;
        std::unordered_map<std::string, std::shared_ptr<Texture>> textureCache; // key must be the texture full absolute path
    }
}

/// <summary>
/// Synchronous texture loading (shouldn't be used anymore, prefer loadTextureAsync)
/// </summary>
std::shared_ptr<engine::Texture> engine::TextureManager::loadTexture(const std::string& path, const TextureSlot& type, TextureFlags flags)
{
    if (path.empty())
        return nullptr;

    // should use load texture async instead !
    logger.warn("Loading sync texture {}", FileSystemManager::getShortenedPath(path));

    int width{}, height{}, nrComponents{};
    unsigned char* data = SOIL_load_image(path.c_str(), &width, &height, &nrComponents, SOIL_LOAD_AUTO);

    if (hasFlag(flags, TextureFlag_InvertY))
        flipImageVertically(data, width, height, nrComponents);


    TextureData textureData{};

    if (data)
    {
        TextureFormat format = getTextureFormat(nrComponents);
        const size_t imageSize = static_cast<size_t>(width) * static_cast<size_t>(height) * static_cast<size_t>(nrComponents);
        std::vector<unsigned char> pixels = std::vector<unsigned char>(data, data + imageSize);
        SOIL_free_image_data(data);

        textureData = TextureData{ width, height, nrComponents, format, flags, pixels };
    }
    else
    {
        logger.error("Texture failed to load at path: {}", path);
        SOIL_free_image_data(data);
        exit(EXIT_FAILURE);
    }

    // add to texture cache
    auto texture = std::make_shared<Texture>(type, path, textureData);
    TextureManagerInternal::textureCache[path] = texture;

    return texture;
}

/// <summary>
/// Asynchronous texture loading
/// </summary>
void engine::TextureManager::requestLoadTextureAsync(engine::TextureSlot slot, const std::string& path, const TextureFlags flags, std::function<void(const std::string&, std::shared_ptr<Texture>)> callback)
{
    if (path.empty())
        return;

    {
        // already loaded
        std::lock_guard<std::mutex> lock(TextureManagerInternal::textureCacheMutex);

        auto textureIt = TextureManagerInternal::textureCache.find(path);
        if (textureIt != TextureManagerInternal::textureCache.end())
        {
            if (callback) {
                callback(path, textureIt->second);
            }

            return;
        }
    }

    // already loading -> register another callback
    {
        std::lock_guard<std::mutex> lock(TextureManagerInternal::asyncLoadingTextureCacheMutex);

        auto existingLoad = TextureManagerInternal::asyncLoadingTextureCache.find(path);
        if (existingLoad != TextureManagerInternal::asyncLoadingTextureCache.end())
        {
            if (callback) {
                existingLoad->second.callbacks.push_back(callback);
            }

            return;
        }
    }

    logger.info("Loading async texture {}", FileSystemManager::getShortenedPath(path));

    AsyncTextureLoadResult asyncResult;

    asyncResult.future =
        std::async(std::launch::async, [path, slot, flags]() -> TexturePayload
            {
                TexturePayload payload;

                if (isKTX2File(path))
                {
                    payload.type = TextureSourceType::KTXTexture;

                    payload.ktxData = ktxLoader::loadKTX(
                        path,
                        slot == TextureSlot::Normal,
                        slot == TextureSlot::Height
                    );

                    if (!payload.ktxData)
                        return payload;

                    payload.width = payload.ktxData->baseWidth;
                    payload.height = payload.ktxData->baseHeight;
                    payload.components = ktxLoader::getKTXComponents(payload.ktxData, isNormalMap(path), isHeightMap(path));
                    payload.slot = slot;
                    payload.flags = flags;

                    return payload;
                }

                payload.type = TextureSourceType::RawPixels;

                const std::string filename = FileSystemManager::getFileName(path);

                if (filename.starts_with('*'))
                {
                    const std::shared_ptr<Texture> tex = getTextureFromCache(path);

                    if (tex)
                    {
                        const TextureData& data = tex->getTextureData();
                        payload.rawData = const_cast<unsigned char*>(data.pixels.data());
                        payload.width = data.width;
                        payload.height = data.height;
                        payload.components = data.channels;
                        payload.slot = slot;
                        payload.flags = flags;
                    }
                }
                else
                {
                    TextureFlags newFlags = flags;
                    if (slot == TextureSlot::Diffuse || slot == TextureSlot::Emissive) {
                        newFlags |= TextureFlag_sRGB;
                    }

                    payload = loadTextureFromFile(path, slot, newFlags);
                }

                return payload;
            });

    if (callback)
    {
        asyncResult.callbacks.push_back(callback);
    }

    std::lock_guard<std::mutex> lock(TextureManagerInternal::asyncLoadingTextureCacheMutex);
    TextureManagerInternal::asyncLoadingTextureCache[path] = std::move(asyncResult);
}

void engine::TextureManager::processLoadTexturesAsync()
{
    //
    // Protect asyncLoadingTextureCache with its own mutex
    //
    std::lock_guard<std::mutex> asyncLock(TextureManagerInternal::asyncLoadingTextureCacheMutex);
    for (auto it = TextureManagerInternal::asyncLoadingTextureCache.begin(); it != TextureManagerInternal::asyncLoadingTextureCache.end();)
    {
        auto& asyncResult = it->second;

        if (asyncResult.future.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
        {
            ++it;
            continue;
        }

        try
        {
            TexturePayload payload = asyncResult.future.get();

            const std::string texturePath = it->first;

            std::vector<unsigned char> pixels;

            TextureData textureData
            {
                payload.width,
                payload.height,
                payload.components,
                getTextureFormat(payload.components),
                payload.flags
            };


            if (payload.type == TextureSourceType::RawPixels && payload.rawData)
            {
                const size_t imageSize = static_cast<size_t>(payload.width) * static_cast<size_t>(payload.height) * static_cast<size_t>(payload.components);
                pixels.assign(payload.rawData, payload.rawData + imageSize);
                textureData.pixels = pixels;
            }
            else if (payload.type == TextureSourceType::KTXTexture && payload.ktxData)
            {
                textureData.ktxTexture = payload.ktxData;
            }

            auto texture = std::make_shared<Texture>(payload.slot, texturePath, std::move(textureData));

            //
            // Protect textureCache with its own mutex
            //
            {
                std::lock_guard<std::mutex> textureLock(TextureManagerInternal::textureCacheMutex);
                TextureManagerInternal::textureCache[texturePath] = texture;
            }

            //
            // Notify all listeners
            //
            for (auto& callback : asyncResult.callbacks)
            {
                if (callback) {
                    callback(texturePath, texture);
                }
            }

            it = TextureManagerInternal::asyncLoadingTextureCache.erase(it);
        }
        catch (const std::exception& e)
        {
            logger.error("Exception while loading texture {} : {}", FileSystemManager::getShortenedPath(it->first), e.what());
            it = TextureManagerInternal::asyncLoadingTextureCache.erase(it);
        }
    }
}

void engine::TextureManager::flipImageVertically(unsigned char* data, int width, int height, int nrComponents)
{
    if (!data) return;

    const int rowSize = width * nrComponents;
    std::vector<unsigned char> rowBuffer(rowSize);

    for (int y = 0; y < height / 2; ++y)
    {
        unsigned char* rowTop = data + y * rowSize;
        unsigned char* rowBottom = data + (height - 1 - y) * rowSize;

        std::memcpy(rowBuffer.data(), rowTop, rowSize);
        std::memcpy(rowTop, rowBottom, rowSize);
        std::memcpy(rowBottom, rowBuffer.data(), rowSize);
    }
}

const std::shared_ptr<engine::Texture> engine::TextureManager::getTextureFromCache(const std::string& texturePath)
{
    auto it = TextureManagerInternal::textureCache.find(texturePath);
    if (it != TextureManagerInternal::textureCache.end())
        return it->second;

    return nullptr;
}

//GLuint engine::TextureManager::createSolidColorTexture(unsigned char r, unsigned char g, unsigned char b, unsigned char a)
//{
//    GLuint texture{};
//    glGenTextures(1, &texture);
//    glBindTexture(GL_TEXTURE_2D, texture);
//
//    // Define a single pixel with the given color
//    unsigned char color[] = { r, g, b, a };
//
//    // Upload the texture data
//    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, color);
//
//    // Set texture filtering parameters
//    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
//    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
//
//    // Set wrapping mode (clamp to edge since it’s a single pixel)
//    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
//    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
//
//    glBindTexture(GL_TEXTURE_2D, 0); // Unbind
//
//    return texture;
//}

//GLuint engine::TextureManager::loadCubemap(const std::vector<std::string>& faces)
//{
//    GLuint textureID;
//    glGenTextures(1, &textureID);
//    glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);
//
//    int width = 0, height = 0, nrComponents = 0;
//    for (unsigned int i = 0; i < faces.size(); i++)
//    {
//        unsigned char* data = SOIL_load_image(faces[i].c_str(), &width, &height, &nrComponents, SOIL_LOAD_AUTO);
//        if (data)
//        {
//            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
//            SOIL_free_image_data(data);
//        }
//        else
//        {
//            logger.error("Cubemap texture failed to load at path: {}", faces[i]);
//            SOIL_free_image_data(data);
//        }
//    }
//    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
//    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
//    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
//    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
//    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
//
//    return textureID;
//}

engine::CubemapTexturePayload engine::TextureManager::loadCubemap(const std::vector<std::string>& paths)
{
    CubemapTexturePayload payload;

    for (const auto& path : paths)
    {
        int width = 0, height = 0, channels = 0;
        unsigned char* image = SOIL_load_image(path.c_str(), &width, &height, &channels, SOIL_LOAD_AUTO);

        if (!image)
        {
            logger.error("Cubemap texture failed to load at path: {}", path);
            continue;
        }

        const size_t imageSize = static_cast<size_t>(width) * height * channels;

        CubemapFaceData face;
        face.width = width;
        face.height = height;
        face.channels = channels;
        face.pixels.assign(image, image + imageSize);

        SOIL_free_image_data(image);

        payload.faces.push_back(std::move(face));
    }

    return payload;
}

GLuint engine::TextureManager::loadHDRImage(const std::string& path, bool alpha, TextureFlags flags)
{
    GLuint textureID;
    int width{}, height{}, nrComponents{};

    float* data = SOIL_load_HDR_image(path.c_str(), &width, &height, &nrComponents, SOIL_LOAD_AUTO);
    if (data)
    {
        GLenum internalFormat = (alpha && nrComponents == 4) ? GL_RGBA32F : GL_RGB32F;
        GLenum format = (alpha && nrComponents == 4) ? GL_RGBA : GL_RGB;

        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);

        glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, GL_FLOAT, data);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, hasFlag(flags, TextureFlag_RepeatTexture) ? GL_REPEAT : GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, hasFlag(flags, TextureFlag_RepeatTexture) ? GL_REPEAT : GL_CLAMP_TO_EDGE);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); // Trilinear filtering
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        glGenerateMipmap(GL_TEXTURE_2D); // Improves quality at different distances

        SOIL_free_float_image_data(data);
    }
    else
    {
        logger.error("HDR texture failed to load at path: {}", path);
        SOIL_free_float_image_data(data);
        exit(EXIT_FAILURE);
    }

    return textureID;
}

engine::TexturePayload engine::TextureManager::loadTextureFromFile(const std::string& path, const TextureSlot& slot, TextureFlags flags)
{
    int width{}, height{}, nrComponents{};
    unsigned char* data = SOIL_load_image(path.c_str(), &width, &height, &nrComponents, SOIL_LOAD_AUTO);

    if (hasFlag(flags, TextureFlag_InvertY))
        flipImageVertically(data, width, height, nrComponents);

    // SOIL_free_image_data muts be called by caller after the texture is uploaded to GPU, otherwise the texture data will be lost and the texture will be black
    return TexturePayload{ TextureSourceType::RawPixels, slot, flags, data, nullptr, width, height, nrComponents };
}

engine::TextureData engine::TextureManager::loadTextureFromMemory(const unsigned char* data, size_t size, const char* path, TextureFlags flags)
{
    int width = 0, height = 0, channels = 0;

    logger.info("Loading memory texture {}", path);

    // Load image from memory buffer using SOIL
    unsigned char* image = SOIL_load_image_from_memory(data, static_cast<int>(size), &width, &height, &channels, SOIL_LOAD_AUTO);

    if (hasFlag(flags, TextureFlag_InvertY))
        flipImageVertically(image, width, height, channels);

    if (!image)
    {
        std::cerr << "Failed to load embedded texture from memory." << std::endl;
        return TextureData{};
    }

    TextureFormat format = getTextureFormat(channels);

    std::vector<unsigned char> pixels;
    if (image)
    {
        const size_t imageSize = static_cast<size_t>(width) * static_cast<size_t>(height) * static_cast<size_t>(channels);
        pixels = std::vector<unsigned char>(image, image + imageSize);
        SOIL_free_image_data(image);
    }

    return TextureData{ width, height, channels, format, flags, pixels };
}

engine::TextureData engine::TextureManager::loadUncompressedTexture(const unsigned char* data, unsigned int width, unsigned int height, TextureFlags flags)
{
    if (!data || height == 0 || width == 0)
    {
        std::cerr << "Invalid uncompressed texture." << std::endl;
        return TextureData{};
    }


    int channels = 4; // aiTexel is always RGBA

    TextureFormat format = getTextureFormat(channels);

    std::vector<unsigned char> pixels;
    if (data)
    {
        const size_t imageSize = static_cast<size_t>(width) * static_cast<size_t>(height) * static_cast<size_t>(channels);
        pixels = std::vector<unsigned char>(data, data + imageSize);
    }

    return TextureData{ (int)width, (int)height, channels, format, flags, pixels };
}

//void engine::TextureManager::checkTextureIsValid(GLuint textureID)
//{
//    // After loading the textures, check if they are valid
//    GLint width2, height2, internalFormat;
//    glBindTexture(GL_TEXTURE_2D, textureID);
//    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &width2);
//    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &height2);
//    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_INTERNAL_FORMAT, &internalFormat);
//    std::cout << "textureID: " << textureID << ", width: " << width2 << ", height: " << height2 << ", format: " << internalFormat << std::endl;
//}

const engine::TextureFormat engine::TextureManager::getTextureFormat(int channels)
{
    TextureFormat format{ TextureFormat::Unknown };

    if (channels == 1) {
        format = TextureFormat::R8;
    }
    else if (channels == 3) {
        format = TextureFormat::RGB8;
    }
    else if (channels == 4) {
        format = TextureFormat::RGBA8;
    }

    return format;
}

bool engine::TextureManager::isNormalMap(const std::string& filename)
{
    return filename.find("normal") != std::string::npos || filename.find("_n") != std::string::npos || filename.find("_norm") != std::string::npos;
}

bool engine::TextureManager::isHeightMap(const std::string& filename)
{
    return filename.find("height") != std::string::npos || filename.find("_h") != std::string::npos;
}

bool engine::TextureManager::isCompressedFile(const std::string& filename)
{
    return isKTXFile(filename) || isKTX2File(filename);
}

bool engine::TextureManager::isDDSFile(const std::string& filename)
{
    return filename.ends_with(".dds");
}

bool engine::TextureManager::isKTXFile(const std::string& filename)
{
    return filename.ends_with(".ktx");
}

bool engine::TextureManager::isKTX2File(const std::string& filename)
{
    return filename.ends_with(".ktx2");
}
