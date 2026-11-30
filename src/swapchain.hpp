#pragma once

#include "device.hpp" 
#include "window.hpp"

#include <vector>

namespace Core {


	class Swapchain {
	public:
		Swapchain(Device& device, Window& window);
		~Swapchain() = default;

		Swapchain(const Swapchain&) = delete;
		Swapchain& operator=(const Swapchain&) = delete;
		Swapchain(Swapchain&&) = delete;
		Swapchain& operator=(Swapchain&&) = delete;


		bool recreate();


		vk::raii::SwapchainKHR& getHandle() { return swapchain; }
		const std::vector<vk::Image>& getImages() const { return images; }
		const std::vector<vk::raii::ImageView>& getImageViews()  const { return imageViews; }
		vk::Format getFormat() const { return surfaceFormat.format; }
		vk::Extent2D getExtent() const { return extent; }
		 u32 getImageCount() const { return static_cast<u32>(images.size()); }
		const vk::raii::Semaphore& getRenderFinishedSemaphore(u32 imageIndex) const {
			return renderFinishedSemaphores[imageIndex];
		}

	private:
		void createSwapchain();
		void createImageViews();
		void createRenderFinishedSemaphores();
		void cleanup();

		vk::SurfaceFormatKHR chooseSurfaceFormat(const std::vector<vk::SurfaceFormatKHR>& available) const;
	    vk::PresentModeKHR choosePresentMode(const std::vector<vk::PresentModeKHR>& available) const;
		vk::Extent2D chooseExtent(const vk::SurfaceCapabilitiesKHR& capabilities) const;
		u32 chooseMinImageCount(const vk::SurfaceCapabilitiesKHR& capabilities) const;

		Device& device;
		Window& window;


		vk::raii::SwapchainKHR swapchain = nullptr;
		std::vector<vk::Image> images;
		std::vector<vk::raii::ImageView> imageViews;
		std::vector<vk::raii::Semaphore> renderFinishedSemaphores;

		vk::SurfaceFormatKHR surfaceFormat{};
		vk::Extent2D extent{};
	};
}