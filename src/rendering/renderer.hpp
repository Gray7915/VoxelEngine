#pragma once

#include "device.hpp"
#include "window.hpp"
#include "swapchain.hpp"
#include "pipeline.hpp"
#include "descriptors.hpp"
#include "buffer.hpp"

#include <vector>
#include "ECS/Components/Camera.hpp"
#include "ECS/Components/Transform.hpp"
#include "ECS/Coordinator.hpp"

namespace Core
{

	// Owns the per-FRAME-IN-FLIGHT objects (command buffers, present-complete semaphores, fences)
	// and drives drawing. Per-IMAGE render-finished semaphores live in Swapchain.
	class Renderer
	{
	public:
		static constexpr u32 MAX_FRAMES_IN_FLIGHT = 2;

		Renderer(Device &device, Window &window, Swapchain &swapchain, Pipeline &pipeline, Descriptors &descriptors,
				 const Buffer &vertexBuffer, const Buffer &indexBuffer, u32 indexCount);
		~Renderer() = default;

		Renderer(const Renderer &) = delete;
		Renderer &operator=(const Renderer &) = delete;
		Renderer(Renderer &&) = delete;
		Renderer &operator=(Renderer &&) = delete;

		void drawFrame(Entity mainCamera);

	private:
		void createCommandBuffers();
		void createSyncObjects();

		void recordCommandBuffer(u32 imageIndex);
		void transitionImageLayout(
			vk::Image image,
			vk::ImageLayout oldLayout,
			vk::ImageLayout newLayout,
			vk::AccessFlags2 srcAccessMask,
			vk::AccessFlags2 dstAccessMask,
			vk::PipelineStageFlags2 srcStageMask,
			vk::PipelineStageFlags2 dstStageMask,
			vk::ImageAspectFlags image_aspect_flags);
		void updateUniformBuffer(u32 currentFrame, Entity mainCamera);
		void recreateSwapchain();

		// References to other engine components (declaration order = constructor init order)
		Device &device;
		Window &window;
		Swapchain &swapchain;
		Pipeline &pipeline;
		Descriptors &descriptors;
		const Buffer &vertexBuffer;
		const Buffer &indexBuffer;
		u32 indexCount;

		// Per frame in flight
		std::vector<vk::raii::CommandBuffer> commandBuffers;
		std::vector<vk::raii::Semaphore> presentCompleteSemaphores;
		std::vector<vk::raii::Fence> inFlightFences;

		u32 frameIndex = 0;
	};
}