#include "app.hpp"

#include <string>
#include <vector>

// Set this from CMake, e.g. target_compile_definitions(app PRIVATE SHADER_DIR="${CMAKE_SOURCE_DIR}/shaders")
#ifndef SHADER_DIR
#define SHADER_DIR "shaders"
#endif

namespace Core {

	namespace {
		const std::vector<Vertex> vertices = {
			{ { -0.5f, -0.5f },{ 1.0f, 0.0f, 0.0f } },
			{ { 0.5f, -0.5f },{ 0.0f, 1.0f, 0.0f } },
			{ { 0.5f,  0.5f },{ 0.0f, 0.0f, 1.0f } },
			{ { -0.5f,  0.5f },{ 1.0f, 1.0f, 1.0f } }
		};

		const std::vector<u16> indices = {
			0, 1, 2, 2, 3, 0
		};
	}

	App::App() :
		window(WIDTH, HEIGHT, "Vulkan"),
		device(window),
		swapchain(device, window),
		descriptors(device, Renderer::MAX_FRAMES_IN_FLIGHT),
		pipeline(device, swapchain.getFormat(), descriptors.getSetLayout(), std::string(SHADER_DIR) + "/slang.spv"),
		vertexBuffer(Buffer::createVertexBuffer(device, vertices)),
		indexBuffer(Buffer::createIndexBuffer(device, indices)),
		renderer(device, window, swapchain, pipeline, descriptors,
			vertexBuffer, indexBuffer, static_cast<u32>(indices.size())) {
	}

	App::~App() {
		// Make sure the GPU is finished with everything before the members below are destroyed.
		try {
			device.getDevice().waitIdle();
		}
		catch (...) {
			// never throw from a destructor
		}
	}

	void App::run() {
		while (!glfwWindowShouldClose(window.getGLFWwindow())) {
			glfwPollEvents();
			renderer.drawFrame();
		}
	}
}