#pragma once

namespace engine
{
    class FontGPUResource
    {
    public:
        virtual ~FontGPUResource() = default;
    };


    class RectGPUResource
    {
    public:
        virtual ~RectGPUResource() = default;

        RectGPUResource() = default;

        RectGPUResource(const RectGPUResource&) = delete;
        RectGPUResource& operator=(const RectGPUResource&) = delete;
    };
}