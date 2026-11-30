#pragma once

#include "device.hpp"
#include "buffer.hpp"
#include "image.hpp"

#include <memory>
#include <string>

namespace Core
{

  // A sampled 2D RGBA texture: image + memory + view + sampler, all RAII.
  // Pixels are uploaded once at construction through a staging buffer.
  class Texture
  {
  public:
    // Loads an image file from disk with stb_image (forced to 4 channels).
    Texture(Device &device, const std::string &filepath, vk::Format format = vk::Format::eR8G8B8A8Srgb);

    // Uploads tightly-packed RGBA8 pixels (width * height * 4 bytes). Use this for your texture atlas:
    //   Texture(device, atlas.atlasPixels, atlas.atlasWidth, atlas.atlasHeight);
    // The pixel data is copied; the caller keeps ownership of it.
    Texture(Device &device, const unsigned char *pixels, u32 width, u32 height, vk::Format format = vk::Format::eR8G8B8A8Srgb);

    ~Texture() = default;

    Texture(const Texture &) = delete;
    Texture &operator=(const Texture &) = delete;
    Texture(Texture &&) noexcept = default;

    const vk::raii::Sampler &getSampler() const { return sampler; }
    const vk::raii::ImageView &getImageView() const { return image.get()->getImageView(); }
    u32 getWidth() const { return width; }
    u32 getHeight() const { return height; }

    // Ready to drop into a vk::WriteDescriptorSet for a combined image sampler.
    vk::DescriptorImageInfo getDescriptorInfo() const
    {
      return {.sampler = *sampler, .imageView = *image.get()->getImageView(), .imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal};
    }

  private:
    void createTexture(const unsigned char *pixels);
    void uploadPixels(const unsigned char *pixels);
    void createSampler();

    void transitionImageLayout(vk::raii::CommandBuffer &cmd, vk::ImageLayout oldLayout, vk::ImageLayout newLayout);

    vk::raii::CommandBuffer beginSingleTimeCommands();
    void endSingleTimeCommands(vk::raii::CommandBuffer &cmd);

    Device &device;
    vk::Format format;
    u32 width = 0;
    u32 height = 0;

    // Destruction order is the reverse of this: sampler, view, image, then its memory.
    std::unique_ptr<Image> image;
    vk::raii::Sampler sampler = nullptr;
  };
}