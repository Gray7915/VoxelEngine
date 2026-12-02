#include "renderer.hpp"
#include <cassert>
#include <chrono>
#include <stdexcept>
#include <iostream>

namespace Core
{

	extern lve::Coordinator &coordinator;

	Renderer::Renderer(Device &device, Window &window, Swapchain &swapchain, Pipeline &pipeline, Descriptors &descriptors,
					   const Buffer &vertexBuffer, const Buffer &indexBuffer, u32 indexCount) : device{device},
																								window{window},
																								swapchain{swapchain},
																								pipeline{pipeline},
																								descriptors{descriptors},
																								vertexBuffer{vertexBuffer},
																								indexBuffer{indexBuffer},
																								indexCount{indexCount}
	{
		createCommandBuffers();
		createSyncObjects();
	}

	void Renderer::createCommandBuffers()
	{
		vk::CommandBufferAllocateInfo allocInfo{.commandPool = *device.getCommandPool(),
												.level = vk::CommandBufferLevel::ePrimary,
												.commandBufferCount = MAX_FRAMES_IN_FLIGHT};
		commandBuffers = vk::raii::CommandBuffers(device.getDevice(), allocInfo);
	}

	void Renderer::createSyncObjects()
	{
		for (u32 i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
		{
			presentCompleteSemaphores.emplace_back(device.getDevice(), vk::SemaphoreCreateInfo());
			inFlightFences.emplace_back(device.getDevice(), vk::FenceCreateInfo{.flags = vk::FenceCreateFlagBits::eSignaled});
		}
	}

	void Renderer::recreateSwapchain()
	{
		// Pipeline is NOT recreated: viewport/scissor are dynamic and dynamic rendering only needs the colour format.
		// recreate() returns false if the window was closed while minimised; the main loop will exit on its own.
		swapchain.recreate();
		window.resetWindowResizedFlag();
	}

	void Renderer::transitionImageLayout(vk::Image image, vk::ImageLayout oldLayout, vk::ImageLayout newLayout, vk::AccessFlags2 srcAccessMask,
										 vk::AccessFlags2 dstAccessMask, vk::PipelineStageFlags2 srcStageMask,
										 vk::PipelineStageFlags2 dstStageMask, vk::ImageAspectFlags image_aspect_flags)
	{
		vk::ImageMemoryBarrier2 barrier = {
			.srcStageMask = srcStageMask,
			.srcAccessMask = srcAccessMask,
			.dstStageMask = dstStageMask,
			.dstAccessMask = dstAccessMask,
			.oldLayout = oldLayout,
			.newLayout = newLayout,
			.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
			.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
			.image = image,
			.subresourceRange = {
				.aspectMask = image_aspect_flags,
				.baseMipLevel = 0,
				.levelCount = 1,
				.baseArrayLayer = 0,
				.layerCount = 1}};
		vk::DependencyInfo dependencyInfo = {.dependencyFlags = {}, .imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &barrier};
		commandBuffers[frameIndex].pipelineBarrier2(dependencyInfo);
	}

	void Renderer::recordCommandBuffer(u32 imageIndex)
	{
		auto &cmd = commandBuffers[frameIndex];
		const vk::Extent2D extent = swapchain.getExtent();

		cmd.begin({});

		transitionImageLayout(
			swapchain.getImages()[imageIndex],
			vk::ImageLayout::eUndefined,
			vk::ImageLayout::eColorAttachmentOptimal,
			{},
			vk::AccessFlagBits2::eColorAttachmentWrite,
			vk::PipelineStageFlagBits2::eColorAttachmentOutput,
			vk::PipelineStageFlagBits2::eColorAttachmentOutput,
			vk::ImageAspectFlagBits::eColor);

		transitionImageLayout(
			swapchain.getDepthImage(),
			vk::ImageLayout::eUndefined,
			vk::ImageLayout::eDepthAttachmentOptimal,
			vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
			vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
			vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
			vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
			vk::ImageAspectFlagBits::eDepth);

		transitionImageLayout(
			swapchain.getColorImage(),
			vk::ImageLayout::eUndefined,
			vk::ImageLayout::eColorAttachmentOptimal,
			vk::AccessFlagBits2::eColorAttachmentWrite,
			vk::AccessFlagBits2::eColorAttachmentWrite,
			vk::PipelineStageFlagBits2::eColorAttachmentOutput,
			vk::PipelineStageFlagBits2::eColorAttachmentOutput,
			vk::ImageAspectFlagBits::eColor);

		vk::ClearValue clearColor = vk::ClearColorValue(0.0f, 0.0f, 0.0f, 1.0f);
		vk::ClearValue clearDepth = vk::ClearDepthStencilValue(1.0f, 0);

		vk::RenderingAttachmentInfo attachmentInfo = {
			.imageView = swapchain.getImageViews()[imageIndex],
			.imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
			.loadOp = vk::AttachmentLoadOp::eClear,
			.storeOp = vk::AttachmentStoreOp::eStore,
			.clearValue = clearColor};

		vk::RenderingAttachmentInfo colorAttachment = {
			.imageView = swapchain.getColorImageView(),
			.imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
			.resolveMode = vk::ResolveModeFlagBits::eAverage,
			.resolveImageView = swapchain.getImageViews()[imageIndex],
			.resolveImageLayout = vk::ImageLayout::eColorAttachmentOptimal,
			.loadOp = vk::AttachmentLoadOp::eClear,
			.storeOp = vk::AttachmentStoreOp::eStore,
			.clearValue = clearColor};

		vk::RenderingAttachmentInfo depthAttachmentInfo = {
			.imageView = swapchain.getDepthImageView(),
			.imageLayout = vk::ImageLayout::eDepthAttachmentOptimal,
			.loadOp = vk::AttachmentLoadOp::eClear,
			.storeOp = vk::AttachmentStoreOp::eDontCare,
			.clearValue = clearDepth};

		vk::RenderingInfo renderingInfo = {
			.renderArea = {.offset = {0, 0}, .extent = extent},
			.layerCount = 1,
			.colorAttachmentCount = 1,
			.pColorAttachments = &attachmentInfo,
			.pDepthAttachment = &depthAttachmentInfo};

		cmd.beginRendering(renderingInfo);
		cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, *pipeline.getPipeline());

		// Viewport and scissor are dynamic state in the pipeline
		cmd.setViewport(0, vk::Viewport(0.0f, static_cast<float>(swapchain.getExtent().height), static_cast<float>(swapchain.getExtent().width), -static_cast<float>(swapchain.getExtent().height), 0.0f, 1.0f));
		cmd.setScissor(0, vk::Rect2D(vk::Offset2D(0, 0), extent));

		cmd.bindVertexBuffers(0, *vertexBuffer.getBuffer(), vk::DeviceSize{0});
		cmd.bindIndexBuffer(*indexBuffer.getBuffer(), 0, vk::IndexType::eUint32); // must match the index type (u16)
		cmd.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, *pipeline.getLayout(), 0,
							   *descriptors.getDescriptorSet(frameIndex), nullptr);
		cmd.drawIndexed(indexCount, 1, 0, 0, 0);
		cmd.endRendering();

		// After rendering: transition to present
		transitionImageLayout(
			swapchain.getImages()[imageIndex],
			vk::ImageLayout::eColorAttachmentOptimal,
			vk::ImageLayout::ePresentSrcKHR,
			vk::AccessFlagBits2::eColorAttachmentWrite,			// srcAccessMask
			{},													// dstAccessMask
			vk::PipelineStageFlagBits2::eColorAttachmentOutput, // srcStage
			vk::PipelineStageFlagBits2::eBottomOfPipe,
			vk::ImageAspectFlagBits::eColor); // dstStage

		cmd.end();
	}

	void Renderer::drawFrame(Entity mainCamera)
	{
		auto &dev = device.getDevice();
		auto &queue = device.getGraphicsQueue();

		auto fenceResult = dev.waitForFences(*inFlightFences[frameIndex], vk::True, UINT64_MAX);
		if (fenceResult != vk::Result::eSuccess)
		{
			throw std::runtime_error("failed to wait for fence!");
		}

		auto [result, imageIndex] = swapchain.getHandle().acquireNextImage(UINT64_MAX, *presentCompleteSemaphores[frameIndex], nullptr);

		if (result == vk::Result::eErrorOutOfDateKHR)
		{
			// Fence has not been reset yet, so returning here is safe.
			recreateSwapchain();
			return;
		}
		if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR)
		{
			assert(result == vk::Result::eTimeout || result == vk::Result::eNotReady);
			throw std::runtime_error("failed to acquire swap chain image!");
		}

		updateUniformBuffer(frameIndex, mainCamera);

		dev.resetFences(*inFlightFences[frameIndex]);

		commandBuffers[frameIndex].reset();
		recordCommandBuffer(imageIndex);

		vk::PipelineStageFlags waitDestinationStageMask(vk::PipelineStageFlagBits::eColorAttachmentOutput);
		const vk::SubmitInfo submitInfo{.waitSemaphoreCount = 1,
										.pWaitSemaphores = &*presentCompleteSemaphores[frameIndex],
										.pWaitDstStageMask = &waitDestinationStageMask,
										.commandBufferCount = 1,
										.pCommandBuffers = &*commandBuffers[frameIndex],
										.signalSemaphoreCount = 1,
										.pSignalSemaphores = &*swapchain.getRenderFinishedSemaphore(imageIndex)};
		queue.submit(submitInfo, *inFlightFences[frameIndex]);

		const vk::PresentInfoKHR presentInfoKHR{.waitSemaphoreCount = 1,
												.pWaitSemaphores = &*swapchain.getRenderFinishedSemaphore(imageIndex),
												.swapchainCount = 1,
												.pSwapchains = &*swapchain.getHandle(),
												.pImageIndices = &imageIndex};
		result = queue.presentKHR(presentInfoKHR);

		// Due to VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS being defined, eErrorOutOfDateKHR can be checked as a result
		// here and does not need to be caught by an exception.
		if ((result == vk::Result::eSuboptimalKHR) || (result == vk::Result::eErrorOutOfDateKHR) || window.wasWindowResized())
		{
			recreateSwapchain();
		}
		else
		{
			// There are no other success codes than eSuccess; on any error code, presentKHR already threw an exception.
			assert(result == vk::Result::eSuccess);
		}
		frameIndex = (frameIndex + 1) % MAX_FRAMES_IN_FLIGHT;
	}

	void Renderer::updateUniformBuffer(u32 currentFrame, Entity mainCamera)
	{
		static auto startTime = std::chrono::high_resolution_clock::now();

		auto currentTime = std::chrono::high_resolution_clock::now();
		float time = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - startTime).count();

		const vk::Extent2D extent = swapchain.getExtent();
		auto &camera = coordinator.GetComponent<CameraComponent>(mainCamera);
		auto &transform = coordinator.GetComponent<Transform>(mainCamera);
		// std::cout << "camrea pos x: " << transform.position.x << " y: "  << transform.position.y << " z: "  << transform.position.z << '\n';
		UniformBufferObject ubo{};
		ubo.model = glm::mat4(1.0f);
		ubo.view = camera.viewMatrix;
		ubo.proj = camera.projectionMatrix;
		ubo.cameraPosition = vec4{transform.position, 1.0};

		descriptors.updateUniform(currentFrame, ubo);
	}
}