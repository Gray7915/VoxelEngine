#pragma once

#include "window.hpp"
#include "device.hpp"
#include "swapchain.hpp"
#include "descriptors.hpp"
#include "pipeline.hpp"
#include "buffer.hpp"
#include "renderer.hpp"

namespace Core {

	// Top-level object: owns every engine component and runs the main loop.
	// Replaces HelloTriangleApplication.
	class App {
	public:
		static constexpr u32 WIDTH = 800;
		static constexpr u32 HEIGHT = 600;

		App();
		~App();

		App(const App&) = delete;
		App& operator=(const App&) = delete;

		void run();

	private:
		// IMPORTANT: members are constructed top-to-bottom and destroyed bottom-to-top.
		// Each member may only depend on members declared above it.
		Window window;
		Device device;
		Swapchain swapchain;
		Descriptors descriptors;
		Pipeline pipeline;
		Buffer vertexBuffer;
		Buffer indexBuffer;
		Renderer renderer;
	};
}