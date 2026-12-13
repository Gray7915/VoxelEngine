#include "app.hpp"

#include <string>
#include <vector>
#include <utility>
#include "utils/modelLoader.hpp"
#ifndef SHADER_DIR
#define SHADER_DIR "shaders"
#endif

#include "world/Area.hpp"

namespace lve
{
	Coordinator coordinator;

}
namespace Core
{
	lve::Coordinator &coordinator = lve::coordinator;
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
		lve::coordinator.Init();
		Core::TextureAtlas::Get().createAtlas();
		ModelLoader::loadModel(MODEL_PATH, vertices, indices);
		Setup::BlockRegistrySetup::SetupBlockRegistry(Blocks::BlockRegistry::Get(), device);
		lve::ECSSystems systems = registerECSComponents(lve::coordinator);

		mainCamera = lve::coordinator.CreateEntity();
		lve::coordinator.AddComponent(mainCamera, InputComponent{});
		lve::coordinator.AddComponent(mainCamera, MovementStats{6.5f, 6.1f});
		lve::coordinator.AddComponent(mainCamera, Transform{.position = ivec3(0, 0, 0)});
		lve::coordinator.AddComponent(mainCamera, CameraComponent{});
		lve::coordinator.AddComponent(mainCamera, RigidBodyComponent{});
		lve::coordinator.AddComponent(mainCamera, GravityComponent{});

		area = std::make_unique<World::Area>(device);

		swapchain = std::make_unique<Swapchain>(device, window);
		textureAtlas = std::make_unique<TextureAtlas>();
		textureAtlas->createAtlas();
		texture = std::make_unique<Texture>(device, textureAtlas->atlasPixels, textureAtlas->atlasWidth, textureAtlas->atlasHeight);
		descriptors = std::make_unique<Descriptors>(device, Renderer::MAX_FRAMES_IN_FLIGHT, *texture);

		pipeline = std::make_unique<Pipeline>(device, swapchain->getFormat(), descriptors->getSetLayout(), std::string(SHADER_DIR) + "/slang.spv");

		vertexBuffer = std::make_unique<Buffer>(Buffer::createVertexBuffer(device, area->chunk.verticies));
		indexBuffer = std::make_unique<Buffer>(Buffer::createIndexBuffer(device, area->chunk.indicies));

		renderer = std::make_unique<Renderer>(device, window, *swapchain, *pipeline, *descriptors, *vertexBuffer, *indexBuffer, static_cast<u32>(area->chunk.indicies.size()));

		netClient.SetChunkHandler([](const Net::ChunkPacket &packet)
								  {
    		printf("Received %d elements:", packet.numElements);
			
			for (int i = 0; i < packet.numElements; ++i){
				printf(" %d", packet.elements[i]);
			}
				
			printf("\n"); });

		netClient.Connect("127.0.0.1:7777");

		// Main loop.
		auto currentTime = std::chrono::steady_clock::now();
		while (!glfwWindowShouldClose(window.getGLFWwindow()))
		{
			auto newTime = std::chrono::steady_clock::now();
			float frameTime = std::chrono::duration<float, std::chrono::seconds::period>(newTime - currentTime).count();
			currentTime = newTime;
			glfwPollEvents();
			netClient.Poll();
			static float acc = 0;
			static int frames = 0;
			acc += frameTime;
			++frames;
			if (acc >= 1.0f)
			{
				printf("FPS: %d (%.1f ms/frame)\n", frames, 1000.0f * acc / frames);
				acc = 0;
				frames = 0;
			}
			static auto lastAttempt = std::chrono::steady_clock::now();
			if (netClient.GetState() == Net::State::Failed &&
				std::chrono::steady_clock::now() - lastAttempt > std::chrono::seconds(2))
			{
				lastAttempt = std::chrono::steady_clock::now();
				netClient.Connect("127.0.0.1:7777");
			}
			auto &input = coordinator.GetComponent<InputComponent>(mainCamera);
			if (input.leftMouseClicked)
			{
				Net::ChunkPacket packet{};
				packet.numElements = 5;
				for (int i = 0; i < packet.numElements; ++i)
					packet.elements[i] = (i + 1) * 10; // 10 20 30 40 50

				if (!netClient.Send(packet))
					puts("Send failed (not connected?)");
			}
			systems.inputSystem->Update(&window);
			systems.cameraSystem->Update(static_cast<float>(WIDTH) / static_cast<float>(HEIGHT));
			systems.movementSystem->UpdateCamera();
			systems.movementSystem->Update(frameTime);
			systems.physicsSystem->Update(frameTime);
			renderer->drawFrame(mainCamera);
		}
	}
}