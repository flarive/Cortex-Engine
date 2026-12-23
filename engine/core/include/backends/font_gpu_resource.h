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


    class SpriteGPUResource
    {
    public:
        SpriteGPUResource() = default;
        virtual ~SpriteGPUResource() = default;

        SpriteGPUResource(const SpriteGPUResource&) = delete;
        SpriteGPUResource& operator=(const SpriteGPUResource&) = delete;

        SpriteGPUResource(SpriteGPUResource&&) = delete;
        SpriteGPUResource& operator=(SpriteGPUResource&&) = delete;
    };
}