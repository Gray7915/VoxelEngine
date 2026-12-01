#include "app.hpp"

#include <string>
#include <vector>
#include <utility>
#include "utils/modelLoader.hpp"
#ifndef SHADER_DIR
#define SHADER_DIR "shaders"
#endif

#include "world/Area.hpp"

namespace Core
{

	std::vector<Vertex> vertices;

	std::vector<u32> indices;

	const std::string MODEL_PATH = "models/viking_room.obj";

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
		Core::TextureAtlas::Get().createAtlas();
		ModelLoader::loadModel(MODEL_PATH, vertices, indices);
		area = std::make_unique<World::Area>(device);
		
		swapchain = std::make_unique<Swapchain>(device, window);
		texture = std::make_unique<Texture>(device, "C:/Users/Patrick/Documents/GitHub/VoxelEngine/Textures/viking_room.png");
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