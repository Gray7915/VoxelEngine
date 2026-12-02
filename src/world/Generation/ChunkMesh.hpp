#pragma once
#include <vector>
#include <glm/glm.hpp>
#include "world/Chunk.hpp"
#include "rendering/device.hpp"
#include "utils/JobTypes.hpp"

namespace World
{
	class ChunkMesh
	{
	public:
		ChunkMesh(Core::Device &device);
		~ChunkMesh() = default;

		MeshResult getMesh(MeshJob &job);

	private:
		Core::Device &device;
	};
}