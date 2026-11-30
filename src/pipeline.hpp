#pragma once

#include "device.hpp"
#include "swapchain.hpp"

#include <string>
#include <vector>

namespace Core
{

	// Owns the graphics pipeline and its layout.
	// Depends only on the colour format (dynamic rendering) and the descriptor set layout,
	// so it does NOT need to be recreated when the swapchain is resized.
	class Pipeline
	{
	public:
		Pipeline(Device &device, vk::Format colorFormat, vk::DescriptorSetLayout descriptorSetLayout, const std::string &shaderPath);
		~Pipeline() = default;

		Pipeline(const Pipeline &) = delete;
		Pipeline &operator=(const Pipeline &) = delete;
		Pipeline(Pipeline &&) = delete;
		Pipeline &operator=(Pipeline &&) = delete;

		vk::raii::Pipeline &getPipeline() { return graphicsPipeline; }
		vk::raii::PipelineLayout &getLayout() { return pipelineLayout; }

	private:
		void createGraphicsPipeline(vk::Format colorFormat,
									vk::DescriptorSetLayout descriptorSetLayout,
									const std::string &shaderPath);

		vk::raii::ShaderModule createShaderModule(const std::vector<char> &code) const;
		static std::vector<char> readFile(const std::string &filename);

		Device &device;
		Swapchain &swapchain;

		vk::raii::PipelineLayout pipelineLayout = nullptr;
		vk::raii::Pipeline graphicsPipeline = nullptr;
	};
}