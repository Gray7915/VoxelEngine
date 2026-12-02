#include "texture.hpp"
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <memory>
#include <stdexcept>

namespace Core
{

    Texture::Texture(Device &device, const std::string &filepath, vk::Format format) : device{device}, format{format}
    {
        int w = 0, h = 0, channels = 0;
        std::unique_ptr<stbi_uc, void (*)(void *)> pixels(
            stbi_load(filepath.c_str(), &w, &h, &channels, STBI_rgb_alpha), &stbi_image_free);
        if (!pixels)
        {
            throw std::runtime_error("failed to load texture image: " + filepath);
        }
        width = static_cast<u32>(w);
        height = static_cast<u32>(h);
        createTexture(pixels.get());
    }

    Texture::Texture(Device &device, const unsigned char *pixels, u32 width, u32 height, vk::Format format) : device{device}, format{format}, width{width}, height{height}
    {
        if (!pixels || width == 0 || height == 0)
        {
            throw std::runtime_error("Texture: invalid pixel data or dimensions");
        }
        createTexture(pixels);
    }

    void Texture::createTexture(const unsigned char *pixels)
    {
        image = std::make_unique<Image>(
            device,
            width,
            height,
            format,
            vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled,
            vk::MemoryPropertyFlagBits::eDeviceLocal,
            vk::ImageAspectFlagBits::eColor,
            vk::ImageTiling::eOptimal,
            vk::SampleCountFlagBits::e1);
        uploadPixels(pixels);
        createSampler();
    }

    void Texture::uploadPixels(const unsigned char *pixels)
    {
        const vk::DeviceSize imageSize = static_cast<vk::DeviceSize>(width) * height * 4;

        Buffer staging(device, imageSize, 1,
                       vk::BufferUsageFlagBits::eTransferSrc,
                       vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
        staging.map();
        staging.write(pixels, imageSize);
        staging.unmap();

        // One command buffer: UNDEFINED -> TRANSFER_DST, copy, TRANSFER_DST -> SHADER_READ_ONLY
        vk::raii::CommandBuffer cmd = beginSingleTimeCommands();

        transitionImageLayout(cmd, vk::ImageLayout::eUndefined, vk::ImageLayout::eTransferDstOptimal);

        vk::BufferImageCopy region{.bufferOffset = 0,
                                   .bufferRowLength = 0,
                                   .bufferImageHeight = 0,
                                   .imageSubresource = {.aspectMask = vk::ImageAspectFlagBits::eColor,
                                                        .mipLevel = 0,
                                                        .baseArrayLayer = 0,
                                                        .layerCount = 1},
                                   .imageOffset = {0, 0, 0},
                                   .imageExtent = {width, height, 1}};
        assert(image != nullptr);
        assert(static_cast<bool>(*image->getHandle()));
        assert(static_cast<bool>(*staging.getBuffer()));
        assert(width > 0);
        assert(height > 0);

        cmd.copyBufferToImage(
            *staging.getBuffer(),
            *image->getHandle(),
            vk::ImageLayout::eTransferDstOptimal,
            region);
        transitionImageLayout(cmd, vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal);

        endSingleTimeCommands(cmd); // waits for the queue, so staging can be destroyed afterwards
    }

    void Texture::transitionImageLayout(vk::raii::CommandBuffer &cmd, vk::ImageLayout oldLayout, vk::ImageLayout newLayout)
    {
        vk::ImageMemoryBarrier2 barrier{.oldLayout = oldLayout,
                                        .newLayout = newLayout,
                                        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                                        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                                        .image = *image.get()->getHandle(),
                                        .subresourceRange = {.aspectMask = vk::ImageAspectFlagBits::eColor,
                                                             .baseMipLevel = 0,
                                                             .levelCount = 1,
                                                             .baseArrayLayer = 0,
                                                             .layerCount = 1}};

        if (oldLayout == vk::ImageLayout::eUndefined && newLayout == vk::ImageLayout::eTransferDstOptimal)
        {
            barrier.srcStageMask = vk::PipelineStageFlagBits2::eNone;
            barrier.srcAccessMask = vk::AccessFlagBits2::eNone;
            barrier.dstStageMask = vk::PipelineStageFlagBits2::eTransfer;
            barrier.dstAccessMask = vk::AccessFlagBits2::eTransferWrite;
        }
        else if (oldLayout == vk::ImageLayout::eTransferDstOptimal && newLayout == vk::ImageLayout::eShaderReadOnlyOptimal)
        {
            barrier.srcStageMask = vk::PipelineStageFlagBits2::eTransfer;
            barrier.srcAccessMask = vk::AccessFlagBits2::eTransferWrite;
            barrier.dstStageMask = vk::PipelineStageFlagBits2::eFragmentShader;
            barrier.dstAccessMask = vk::AccessFlagBits2::eShaderSampledRead;
        }
        else
        {
            throw std::invalid_argument("unsupported layout transition!");
        }

        vk::DependencyInfo dependencyInfo{.imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &barrier};
        cmd.pipelineBarrier2(dependencyInfo);
    }

    vk::raii::CommandBuffer Texture::beginSingleTimeCommands()
    {
        vk::CommandBufferAllocateInfo allocInfo{.commandPool = *device.getCommandPool(),
                                                .level = vk::CommandBufferLevel::ePrimary,
                                                .commandBufferCount = 1};
        vk::raii::CommandBuffer cmd = std::move(device.getDevice().allocateCommandBuffers(allocInfo).front());
        cmd.begin({.flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit});
        return cmd;
    }

    void Texture::endSingleTimeCommands(vk::raii::CommandBuffer &cmd)
    {
        cmd.end();
        vk::SubmitInfo submitInfo{.commandBufferCount = 1, .pCommandBuffers = &*cmd};
        device.getGraphicsQueue().submit(submitInfo, nullptr);
        device.getGraphicsQueue().waitIdle();
    }

    void Texture::createSampler()
    {
        vk::SamplerCreateInfo samplerInfo{.magFilter = vk::Filter::eNearest,
                                          .minFilter = vk::Filter::eNearest,
                                          .mipmapMode = vk::SamplerMipmapMode::eNearest,
                                          .addressModeU = vk::SamplerAddressMode::eClampToEdge,
                                          .addressModeV = vk::SamplerAddressMode::eClampToEdge,
                                          .addressModeW = vk::SamplerAddressMode::eClampToEdge,
                                          .mipLodBias = 0.0f,
                                          .anisotropyEnable = vk::False,
                                          .maxAnisotropy = 1.0f,
                                          .compareEnable = vk::False,
                                          .compareOp = vk::CompareOp::eAlways,
                                          .minLod = 0.0f,
                                          .maxLod = 0.0f,
                                          .borderColor = vk::BorderColor::eIntOpaqueBlack,
                                          .unnormalizedCoordinates = vk::False};
        sampler = vk::raii::Sampler(device.getDevice(), samplerInfo);
    }
}