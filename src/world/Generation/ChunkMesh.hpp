#pragma once
#include <vector>
#include <glm/glm.hpp>
#include "world/Chunk.hpp"
#include "rendering/device.hpp"

namespace World
{
	class ChunkMesh
	{
	public:
		ChunkMesh(Core::Device &device);
		~ChunkMesh() = default;

		void getMesh();

	private:
		Core::Device &device;
	};
}