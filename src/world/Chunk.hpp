#pragma once
#include <vector>
#include "utils/vertex.hpp"
#include "utils/Constants.hpp"
#include "VoxelData.hpp"
#include "rendering/device.hpp"
namespace World
{
	struct ChunkMeshData
	{
		std::vector<Core::Vertex> verticies;
		std::vector<u32> indicies;
	};

	class Chunk
	{
	public:
		Chunk(Core::Device &Device, vec3 offset);
		~Chunk();
		
		void setVoxelData(VoxelData data) { this->voxelData = data; };

	public:
		VoxelData voxelData;
	};
}
