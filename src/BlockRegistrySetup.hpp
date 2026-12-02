#pragma once
#include "World/Blocks/BlockRegistry.hpp"
#include "World/Blocks/Block.hpp"
#include "rendering/device.hpp"

namespace Setup
{
    class BlockRegistrySetup
    {
    public:
        static void SetupBlockRegistry(Blocks::BlockRegistry &blockRegistry, Core::Device &device);
        static Blocks::BlockBehaviourType parseBehaviourType(const std::string &str);
        static Blocks::RenderType parseRenderType(const std::string &str);
    };
}
