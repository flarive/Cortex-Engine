#pragma once

#include "../texture_gpu_resource.h"

#include "../../common_defines.h"

namespace engine
{
    class VulkanTextureGPUResource final : public TextureGPUResource
    {
    public:
        VkImage image{};
        VkImageView imageView{};
        VkDeviceMemory memory{};
        VkSampler sampler{};
    };
}