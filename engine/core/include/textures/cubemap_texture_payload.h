#pragma once

namespace engine
{
    struct CubemapFaceData final
    {
        int width{};
        int height{};
        int channels{};

        std::vector<unsigned char> pixels;
    };

    struct CubemapTexturePayload final
    {
        std::vector<CubemapFaceData> faces;
    };
}
