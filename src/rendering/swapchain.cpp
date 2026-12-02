#include "swapchain.hpp"

#include <algorithm>
#include <cassert>
#include <limits>

namespace Core
{

	Swapchain::Swapchain(Device &device, Window &window) : device{device}, window{window}
	{
		createSwapchain();
		createImageViews();
		createRenderFinishedSemaphores();
		createColorResources();
		createDepthResources();
	}

	void Swapchain::createSwapchain()
	{
		auto &physicalDevice = device.getPhysicalDevice();
		auto &surface = device.getSurface();

		vk::SurfaceCapabilitiesKHR surfaceCapabilities = physicalDevice.getSurfaceCapabilitiesKHR(*surface);
		extent = chooseExtent(surfaceCapabilities);
		u32 minImageCount = chooseMinImageCount(surfaceCapabilities);

		std::vector<vk::SurfaceFormatKHR> availableFormats = physicalDevice.getSurfaceFormatsKHR(*surface);
		surfaceFormat = chooseSurfaceFormat(availableFormats);

		std::vector<vk::PresentModeKHR> availablePresentModes = physicalDevice.getSurfacePresentModesKHR(*surface);
		vk::PresentModeKHR presentMode = choosePresentMode(availablePresentModes);

		vk::SwapchainCreateInfoKHR createInfo{.surface = *surface,
											  .minImageCount = minImageCount,
											  .imageFormat = surfaceFormat.format,
											  .imageColorSpace = surfaceFormat.colorSpace,
											  .imageExtent = extent,
											  .imageArrayLayers = 1,
											  .imageUsage = vk::ImageUsageFlagBits::eColorAttachment,
											  .imageSharingMode = vk::SharingMode::eExclusive,
											  .preTransform = surfaceCapabilities.currentTransform,
											  .compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque,
											  .presentMode = presentMode,
											  .clipped = vk::True,
											  // VK_NULL_HANDLE on first creation, the previous swapchain on recreate
											  .oldSwapchain = *swapchain};

		// Build the new one first, then move it in; the old swapchain is destroyed by the assignment.
		vk::raii::SwapchainKHR newSwapchain(device.getDevice(), createInfo);
		swapchain = std::move(newSwapchain);
		images = swapchain.getImages();
	}

	void Swapchain::createImageViews()
	{
		assert(imageViews.empty());

		imageViews.reserve(images.size());

		for (auto &image : images)
		{
			imageViews.emplace_back(
				Image::createImageView(device, image, surfaceFormat.format, vk::ImageAspectFlagBits::eColor));
		}
	}

	// One per swapchain IMAGE (indexed by imageIndex from acquireNextImage).
	// Per-frame-in-flight semaphores and fences live in Renderer.
	void Swapchain::createRenderFinishedSemaphores()
	{
		assert(renderFinishedSemaphores.empty());

		renderFinishedSemaphores.reserve(images.size());
		for (size_t i = 0; i < images.size(); i++)
		{
			renderFinishedSemaphores.emplace_back(device.getDevice(), vk::SemaphoreCreateInfo());
		}
	}

	/*
		Swapchain extent is the resolution of the swapchain images, and is almost always the exact resolution of the window we're
			drawing pixels to. The range of possible resolutions is defined in vk::SurfaceCapabilitiesKHR structure. Vulkan tells
			us to match the resolution of the window by setting teh width and height in the currentExtent member. However, some window
			managers do allow us to differ here, and this is indicated by setting the width and height in currentExtent to a
			special value: the maximum value of uint32_t. In that case we'll pick the resolution that best matches the window
			within the minImageExtent and the maxImageExtent bounds, but we must specify the resolution in the correct unit.

		GLFW uses two units when measuring sizes: pixels and screen coordinates. The WIDTH and HEIGHT specified earlier are measured
			in screen coordinates. But Vulkan works in pixels so we must specify the swapchain extent in pixels aswell. On high DPI
			displays (apple retina) screen coordinates don't correspond to pixels. Instead due to the higher pixel density, the
			resolution of the window in pixels will be larger than the resolution in screen coordinates. Instead we must use
			glfwGetFramebufferSize to query the resolution of the window in pixel before matching it against the minimum and
			maximum image extent.
	*/
	vk::Extent2D Swapchain::chooseExtent(vk::SurfaceCapabilitiesKHR const &capabilities) const
	{
		// currentExtent is only set to the special "undefined" value described above
		// when the window manager lets us choose the extent ourselves; any other value
		// means the surface already dictates a fixed extent that we must use as-is.
		if (capabilities.currentExtent.width != std::numeric_limits<u32>::max())
		{
			return capabilities.currentExtent;
		}
		int width = 0, height = 0;
		glfwGetFramebufferSize(window.getGLFWwindow(), &width, &height);

		return {
			std::clamp<u32>(static_cast<u32>(width), capabilities.minImageExtent.width, capabilities.maxImageExtent.width),
			std::clamp<u32>(static_cast<u32>(height), capabilities.minImageExtent.height, capabilities.maxImageExtent.height)};
	}

	u32 Swapchain::chooseMinImageCount(vk::SurfaceCapabilitiesKHR const &capabilities) const
	{
		u32 count = std::max(3u, capabilities.minImageCount);
		// maxImageCount == 0 means "no upper limit"
		if (capabilities.maxImageCount > 0)
		{
			count = std::min(count, capabilities.maxImageCount);
		}
		return count;
	}

	/*
		Presentation mode represents the conditions for showing images to the screen. There are four modes.
		- vk::PresentModeKHR::eImmediate: Images submitted are submitted immediately, can result in tearing.
		- vk::PresentModeKHR::eFifo: The swap chain is a queue that teh screen takes images from when its refereshed,
			similary to vertical sync.
		- vk::PresentModeKHR::eFifoRelaxed: Instead of waiting for a vertical blank like the last mode an image is
			transferred right away.
		- vk::PresentModeKHR::eMailBox: Instead of blocking an application when a queue is full it simply replaces
			images with newer images. This allows for rendering as many frames as possible without tearing.
	*/
	vk::PresentModeKHR Swapchain::choosePresentMode(std::vector<vk::PresentModeKHR> const &availablePresentModes) const
	{
		assert(std::ranges::any_of(availablePresentModes, [](auto presentMode)
								   { return presentMode == vk::PresentModeKHR::eFifo; }));
		return std::ranges::any_of(availablePresentModes,
								   [](const vk::PresentModeKHR value)
								   { return vk::PresentModeKHR::eMailbox == value; })
				   ? vk::PresentModeKHR::eMailbox
				   : vk::PresentModeKHR::eFifo;
	}

	vk::SurfaceFormatKHR Swapchain::chooseSurfaceFormat(std::vector<vk::SurfaceFormatKHR> const &availableFormats) const
	{
		const auto formatIt = std::ranges::find_if(
			availableFormats,
			[](const auto &format)
			{
				return format.format == vk::Format::eB8G8R8A8Srgb && format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear;
			});

		return formatIt != availableFormats.end() ? *formatIt : availableFormats[0];
	}

	// Destroys everything that depends on the current images. The swapchain handle itself is kept
	// so createSwapchain() can pass it as oldSwapchain.
	void Swapchain::cleanup()
	{
		renderFinishedSemaphores.clear();
		imageViews.clear();
	}

	bool Swapchain::recreate()
	{
		GLFWwindow *glfwWindow = window.getGLFWwindow();

		int width = 0, height = 0;
		glfwGetFramebufferSize(glfwWindow, &width, &height);
		while ((width == 0 || height == 0) && !glfwWindowShouldClose(glfwWindow))
		{
			glfwWaitEvents();
			glfwGetFramebufferSize(glfwWindow, &width, &height);
		}
		if (glfwWindowShouldClose(glfwWindow))
		{
			return false;
		}

		device.getDevice().waitIdle();

		cleanup();
		createSwapchain();
		createImageViews();
		createRenderFinishedSemaphores();
		createDepthResources();
		createColorResources();
		return true;
	}

	void Swapchain::createDepthResources()
	{
		vk::Format depthFormat = device.findDepthFormat();
		depthImage = std::make_unique<Image>(device, extent.width, extent.height, depthFormat, vk::ImageUsageFlagBits::eDepthStencilAttachment,
											 vk::MemoryPropertyFlagBits::eDeviceLocal, vk::ImageAspectFlagBits::eDepth, vk::ImageTiling::eOptimal, device.getMaxUsableSampleCount());
	}

	void Swapchain::createColorResources()
	{
		colorImage = std::make_unique<Image>(device, extent.width, extent.height, surfaceFormat.format, vk::ImageUsageFlagBits::eTransientAttachment | vk::ImageUsageFlagBits::eColorAttachment,
											 vk::MemoryPropertyFlagBits::eDeviceLocal, vk::ImageAspectFlagBits::eColor, vk::ImageTiling::eOptimal, device.getMaxUsableSampleCount());
		colorImage.get()->createImageView(device, colorImage->getHandle(), surfaceFormat.format, vk::ImageAspectFlagBits::eColor);
	}
}