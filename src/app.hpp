#pragma once

#include "./rendering/window.hpp"
#include "./rendering/device.hpp"
#include "./rendering/swapchain.hpp"
#include "./rendering/descriptors.hpp"
#include "./rendering/pipeline.hpp"
#include "./rendering/buffer.hpp"
#include "./rendering/renderer.hpp"
#include "./rendering/Texture.hpp"
#include "./rendering/TextureAtlas.hpp"

#include "world/Area.hpp"
#include <memory>

namespace Core
{
    class App
    {
    public:
        static constexpr u32 WIDTH = 800;
        static constexpr u32 HEIGHT = 600;

        App();
        ~App();

        App(const App &) = delete;
        App &operator=(const App &) = delete;

        void run();

    private:
        // Core dependencies
        Window window;
        Device device;

        // Resources initialized after the texture atlas is created
        std::unique_ptr<Swapchain> swapchain;
        std::unique_ptr<Texture> texture;
        std::unique_ptr<Descriptors> descriptors;
        std::unique_ptr<Pipeline> pipeline;

        std::unique_ptr<Buffer> vertexBuffer;
        std::unique_ptr<Buffer> indexBuffer;

        std::unique_ptr<Renderer> renderer;
        std::unique_ptr<World::Area> area;
    };
}