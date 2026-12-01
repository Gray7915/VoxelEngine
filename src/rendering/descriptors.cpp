#include "descriptors.hpp"

#include <array>
#include <cassert>

namespace Core
{

	Descriptors::Descriptors(Device &device, u32 framesInFlight, const Texture &texture) : device{device}, framesInFlight{framesInFlight}
	{
		createSetLayout();
		createUniformBuffers();
		createPool();
		createSets(texture);
	}

	void Descriptors::createSetLayout()
	{
		std::array<vk::DescriptorSetLayoutBinding, 2> bindings{{{.binding = 0,
																 .descriptorType = vk::DescriptorType::eUniformBuffer,
																 .descriptorCount = 1,
																 .stageFlags = vk::ShaderStageFlagBits::eVertex},
																{.binding = 1,
																 .descriptorType = vk::DescriptorType::eCombinedImageSampler,
																 .descriptorCount = 1,
																 .stageFlags = vk::ShaderStageFlagBits::eFragment}}};

		vk::DescriptorSetLayoutCreateInfo layoutInfo{.bindingCount = static_cast<u32>(bindings.size()),
													 .pBindings = bindings.data()};
		setLayout = vk::raii::DescriptorSetLayout(device.getDevice(), layoutInfo);
	}

	void Descriptors::createUniformBuffers()
	{
		uniformBuffers.reserve(framesInFlight);
		for (u32 i = 0; i < framesInFlight; i++)
		{
			uniformBuffers.push_back(Buffer::createUniform(device, sizeof(UniformBufferObject)));
		}
	}

	void Descriptors::createPool()
	{
		// One of each descriptor type per set, and one set per frame in flight
		std::array<vk::DescriptorPoolSize, 2> poolSizes{{{.type = vk::DescriptorType::eUniformBuffer, .descriptorCount = framesInFlight},
														 {.type = vk::DescriptorType::eCombinedImageSampler, .descriptorCount = framesInFlight}}};

		// eFreeDescriptorSet is required because vk::raii::DescriptorSet frees itself on destruction
		vk::DescriptorPoolCreateInfo poolInfo{.flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
											  .maxSets = framesInFlight,
											  .poolSizeCount = static_cast<u32>(poolSizes.size()),
											  .pPoolSizes = poolSizes.data()};
		pool = vk::raii::DescriptorPool(device.getDevice(), poolInfo);
	}

	void Descriptors::createSets(const Texture &texture)
	{
		std::vector<vk::DescriptorSetLayout> layouts(framesInFlight, *setLayout);
		vk::DescriptorSetAllocateInfo allocInfo{.descriptorPool = *pool,
												.descriptorSetCount = static_cast<u32>(layouts.size()),
												.pSetLayouts = layouts.data()};
		sets = device.getDevice().allocateDescriptorSets(allocInfo);

		// Same texture for every frame in flight
		vk::DescriptorImageInfo imageInfo = texture.getDescriptorInfo();

		for (u32 i = 0; i < framesInFlight; i++)
		{
			vk::DescriptorBufferInfo bufferInfo = uniformBuffers[i].getDescriptorInfo();

			std::array<vk::WriteDescriptorSet, 2> writes{{{.dstSet = *sets[i],
														   .dstBinding = 0,
														   .dstArrayElement = 0,
														   .descriptorCount = 1,
														   .descriptorType = vk::DescriptorType::eUniformBuffer,
														   .pBufferInfo = &bufferInfo},
														  {.dstSet = *sets[i],
														   .dstBinding = 1,
														   .dstArrayElement = 0,
														   .descriptorCount = 1,
														   .descriptorType = vk::DescriptorType::eCombinedImageSampler,
														   .pImageInfo = &imageInfo}}};
			device.getDevice().updateDescriptorSets(writes, {});
		}
	}

	void Descriptors::updateUniform(u32 frameIndex, const UniformBufferObject &ubo)
	{
		assert(frameIndex < framesInFlight);
		uniformBuffers[frameIndex].write(&ubo, sizeof(ubo));
	}
}