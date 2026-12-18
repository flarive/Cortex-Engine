#pragma once

#include "../texture_gpu_resource.h"

#include "../../common_defines.h"

namespace engine
{
    class VulkanTextureGPUResource final : public TextureGPUResource
    {
    public:
        //VulkanTextureGPUResource() = delete;
        VulkanTextureGPUResource() = default;

        
        explicit VulkanTextureGPUResource(VkDevice _device)
            : device(_device)
        {}

        ~VulkanTextureGPUResource() override
        {
            if (device == VK_NULL_HANDLE)
                return;

            if (sampler != VK_NULL_HANDLE)
            {
                vkDestroySampler(device, sampler, nullptr);
                sampler = VK_NULL_HANDLE;
            }

            if (imageView != VK_NULL_HANDLE)
            {
                vkDestroyImageView(device, imageView, nullptr);
                imageView = VK_NULL_HANDLE;
            }

            if (image != VK_NULL_HANDLE)
            {
                vkDestroyImage(device, image, nullptr);
                image = VK_NULL_HANDLE;
            }

            if (memory != VK_NULL_HANDLE)
            {
                vkFreeMemory(device, memory, nullptr);
                memory = VK_NULL_HANDLE;
            }
        }

        VulkanTextureGPUResource(const VulkanTextureGPUResource&) = delete;
        VulkanTextureGPUResource& operator=(const VulkanTextureGPUResource&) = delete;

        VkDevice device{ VK_NULL_HANDLE };

        VkImage image{ VK_NULL_HANDLE };
        VkImageView imageView{ VK_NULL_HANDLE };
        VkDeviceMemory memory{ VK_NULL_HANDLE };
        VkSampler sampler{ VK_NULL_HANDLE };
    };
}