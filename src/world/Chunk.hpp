#pragma once
#include <vector>
#include "utils/vertex.hpp"
#include "utils/Constants.hpp"
#include "World/VoxelData.hpp"
#include "World/NeighborVoxelInfo.hpp"
#include "rendering/device.hpp"
namespace World
{
	class Chunk
	{
	public:
		Chunk() = default;
		~Chunk() = default;

		void setVoxelData(VoxelData data) { this->voxelData = data; };
		std::vector<Core::Vertex> verticies;
		std::vector<u32> indicies;

	public:
		VoxelData voxelData;
		NeighborVoxelInfo neighborVoxelData;
	};
}
