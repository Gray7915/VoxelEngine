#pragma once

#include "utils/types.hpp"
#include "World/VoxelData.hpp"
#include "World/NeighborVoxelInfo.hpp"
#include "rendering/device.hpp"
#include "utils/vertex.hpp"

struct MeshJob
{
	ivec3 chunkCoord = ivec3(0, 0, 0);
	ivec3 worldOffset = ivec3(0, 0, 0);
	World::VoxelData voxelData;
	World::NeighborVoxelInfo neighborVoxelData;
	bool isFirstMesh = false;
};

struct MeshResult
{
	glm::ivec3 chunkCoord;
	std::vector<Core::Vertex> verticies;
	std::vector<u32> indices;
	bool isFirstMesh = false;
};