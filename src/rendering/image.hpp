#pragma once

#include "device.hpp"

namespace Core
{

	class Image
	{
	public:
		Image(
			Device &device,
			u32 width,
			u32 height,
			vk::Format format,
			vk::ImageUsageFlags usage,
			vk::MemoryPropertyFlags properties,
			vk::ImageAspectFlags aspectFlags,
			vk::ImageTiling tiling = vk::ImageTiling::eOptimal,
			vk::SampleCountFlagBits numSamples = vk::SampleCountFlagBits::e1);

		~Image() = default;

		Image(const Image &) = delete;
		Image &operator=(const Image &) = delete;
		Image(Image &&) = delete;
		Image &operator=(Image &&) = delete;

		const vk::raii::Image &getHandle() const
		{
			return image;
		}

		const vk::raii::ImageView &getImageView() const
		{
			return imageView;
		}

		vk::Format getFormat() const
		{
			return format;
		}

		u32 getWidth() const
		{
			return width;
		}

		u32 getHeight() const
		{
			return height;
		}

		void createImageView(vk::ImageAspectFlags aspectFlags, vk::Format viewFormat = vk::Format::eUndefined);
		static vk::raii::ImageView createImageView(Device &device, vk::Image image, vk::Format format, vk::ImageAspectFlags aspectFlags);
		vk::raii::ImageView createImageView(vk::Format format, vk::ImageAspectFlags aspectFlags) const;

	private:
		void createImage(vk::ImageUsageFlags usage, vk::MemoryPropertyFlags properties, vk::ImageTiling tiling);

		Device &device;

		vk::Format format;
		u32 width;
		u32 height;

		// Declaration order ensures correct destruction.
		vk::raii::DeviceMemory memory = nullptr;
		vk::raii::Image image = nullptr;
		vk::raii::ImageView imageView = nullptr;

		u32 mipLevels = 0;
		vk::SampleCountFlagBits numSamples;
	};

}