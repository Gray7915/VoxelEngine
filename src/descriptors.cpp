#include "descriptors.hpp"

#include <cassert>

namespace Core {

	Descriptors::Descriptors(Device& device, u32 framesInFlight) :
		device{ device }, framesInFlight{ framesInFlight } {
		createSetLayout();
		createUniformBuffers();
		createPool();
		createSets();
	}

	void Descriptors::createSetLayout()
	{
		vk::DescriptorSetLayoutBinding uboBinding{ .binding = 0,
												   .descriptorType = vk::DescriptorType::eUniformBuffer,
												   .descriptorCount = 1,
												   .stageFlags = vk::ShaderStageFlagBits::eVertex };
		vk::DescriptorSetLayoutCreateInfo layoutInfo{ .bindingCount = 1, .pBindings = &uboBinding };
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
		vk::DescriptorPoolSize poolSize{ .type = vk::DescriptorType::eUniformBuffer, .descriptorCount = framesInFlight };
		// eFreeDescriptorSet is required because vk::raii::DescriptorSet frees itself on destruction
		vk::DescriptorPoolCreateInfo poolInfo{ .flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
											   .maxSets = framesInFlight,
											   .poolSizeCount = 1,
											   .pPoolSizes = &poolSize };
		pool = vk::raii::DescriptorPool(device.getDevice(), poolInfo);
	}

	void Descriptors::createSets()
	{
		std::vector<vk::DescriptorSetLayout> layouts(framesInFlight, *setLayout);
		vk::DescriptorSetAllocateInfo allocInfo{ .descriptorPool = *pool,
												 .descriptorSetCount = static_cast<u32>(layouts.size()),
												 .pSetLayouts = layouts.data() };
		sets = device.getDevice().allocateDescriptorSets(allocInfo);

		for (u32 i = 0; i < framesInFlight; i++)
		{
			vk::DescriptorBufferInfo bufferInfo = uniformBuffers[i].getDescriptorInfo();
			vk::WriteDescriptorSet write{ .dstSet = *sets[i],
										  .dstBinding = 0,
										  .dstArrayElement = 0,
										  .descriptorCount = 1,
										  .descriptorType = vk::DescriptorType::eUniformBuffer,
										  .pBufferInfo = &bufferInfo };
			device.getDevice().updateDescriptorSets(write, {});
		}
	}

	void Descriptors::updateUniform(u32 frameIndex, const UniformBufferObject& ubo)
	{
		assert(frameIndex < framesInFlight);
		uniformBuffers[frameIndex].write(&ubo, sizeof(ubo));
	}
}