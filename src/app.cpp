#include "app.hpp"

#include <string>
#include <vector>
#include <utility>

#ifndef SHADER_DIR
#define SHADER_DIR "shaders"
#endif

namespace Core
{
	namespace
	{
		const std::vector<Vertex> vertices = {
			{{-0.5f, -0.5f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}},
			{{0.5f, -0.5f, 0.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}},
			{{0.5f, 0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},
			{{-0.5f, 0.5f, 0.0f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}},

			{{-0.5f, -0.5f, -0.5f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}},
			{{0.5f, -0.5f, -0.5f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}},
			{{0.5f, 0.5f, -0.5f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},
			{{-0.5f, 0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}}};

		const std::vector<uint16_t> indices = {
			0, 1, 2, 2, 3, 0,
			4, 5, 6, 6, 7, 4};
	}

	App::App()
		: window(WIDTH, HEIGHT, "Vulkan"),
		  device(window)
	{
	}

	App::~App()
	{
		try
		{
			device.getDevice().waitIdle();
		}
		catch (...)
		{
		}
	}

	void App::run()
	{
		lve::TextureAtlas::Get().createAtlas();

		swapchain = std::make_unique<Swapchain>(device, window);
		texture = std::make_unique<Texture>(device, "C:/Users/Patrick/Documents/GitHub/VoxelEngine/Textures/652234-statue-1275469.jpg");
		descriptors = std::make_unique<Descriptors>(device, Renderer::MAX_FRAMES_IN_FLIGHT, *texture);

		pipeline = std::make_unique<Pipeline>(device, swapchain->getFormat(), descriptors->getSetLayout(), std::string(SHADER_DIR) + "/slang.spv");

		vertexBuffer = std::make_unique<Buffer>(Buffer::createVertexBuffer(device, vertices));

		indexBuffer = std::make_unique<Buffer>(Buffer::createIndexBuffer(device, indices));

		renderer = std::make_unique<Renderer>(device, window, *swapchain, *pipeline, *descriptors, *vertexBuffer, *indexBuffer, static_cast<u32>(indices.size()));

		// Main loop.
		while (!glfwWindowShouldClose(window.getGLFWwindow()))
		{
			glfwPollEvents();
			renderer->drawFrame();
		}
	}
}