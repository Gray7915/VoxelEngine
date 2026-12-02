#include "image.hpp"
#include <iostream>

namespace Core
{

	Image::Image(
		Device &device,
		u32 width,
		u32 height,
		vk::Format format,
		vk::ImageUsageFlags usage,
		vk::MemoryPropertyFlags properties,
		vk::ImageAspectFlags aspectFlags,
		vk::ImageTiling tiling,
		vk::SampleCountFlagBits numSamples)
		: device{device},
		  format{format},
		  width{width},
		  height{height},
		  numSamples{numSamples}
	{
		createImage(usage, properties, tiling);
		createImageView(aspectFlags);
	}

	void Image::createImage(vk::ImageUsageFlags usage, vk::MemoryPropertyFlags properties, vk::ImageTiling tiling)
	{
		auto &dev = device.getDevice();

		vk::ImageCreateInfo imageInfo{
			.imageType = vk::ImageType::e2D,
			.format = format,
			.extent = {width, height, 1},
			.mipLevels = 1,
			.arrayLayers = 1,
			.samples = vk::SampleCountFlagBits::e1,
			.tiling = tiling,
			.usage = usage,
			.sharingMode = vk::SharingMode::eExclusive,
			.initialLayout = vk::ImageLayout::eUndefined};

		image = vk::raii::Image(dev, imageInfo);
		vk::MemoryRequirements requirements = image.getMemoryRequirements();

		vk::MemoryAllocateInfo allocInfo{
			.allocationSize = requirements.size,
			.memoryTypeIndex = device.findMemoryType(
				requirements.memoryTypeBits,
				properties)};

		memory = vk::raii::DeviceMemory(dev, allocInfo);

		image.bindMemory(*memory, 0);
	}

	void Image::createImageView(vk::ImageAspectFlags aspectFlags, vk::Format viewFormat)
	{
		// If no format was specified, use the image's format.
		if (viewFormat == vk::Format::eUndefined)
		{
			viewFormat = format;
		}

		vk::ImageViewCreateInfo viewInfo{
			.image = *image,
			.viewType = vk::ImageViewType::e2D,
			.format = viewFormat,
			.subresourceRange = {
				.aspectMask = aspectFlags,
				.baseMipLevel = 0,
				.levelCount = 1,
				.baseArrayLayer = 0,
				.layerCount = 1}};

		imageView = vk::raii::ImageView(
			device.getDevice(),
			viewInfo);
	}

	vk::raii::ImageView Image::createImageView(vk::Format format, vk::ImageAspectFlags aspectFlags) const
	{
		vk::ImageViewCreateInfo viewInfo{
			.image = *image,
			.viewType = vk::ImageViewType::e2D,
			.format = format,
			.subresourceRange = {
				.aspectMask = aspectFlags,
				.baseMipLevel = 0,
				.levelCount = 1,
				.baseArrayLayer = 0,
				.layerCount = 1}};

		return vk::raii::ImageView(device.getDevice(), viewInfo);
	}

	vk::raii::ImageView Image::createImageView(Device &device, vk::Image image, vk::Format format, vk::ImageAspectFlags aspectFlags)
	{
		vk::ImageViewCreateInfo viewInfo{
			.image = image,
			.viewType = vk::ImageViewType::e2D,
			.format = format,
			.subresourceRange = {
				.aspectMask = aspectFlags,
				.baseMipLevel = 0,
				.levelCount = 1,
				.baseArrayLayer = 0,
				.layerCount = 1}};

		return vk::raii::ImageView(device.getDevice(), viewInfo);
	}

}