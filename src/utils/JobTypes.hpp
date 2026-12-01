#pragma once

#include "utils/types.hpp"
#include "world/VoxelData.hpp"
#include "world/NeighborVoxelInfo.hpp"
#include "rendering/device.hpp"
#include "utils/vertex.hpp"

struct MeshJob
{
	ivec3 chunkCoord;
	ivec3 worldOffset;
	World::VoxelData voxelData;
	World::NeighborVoxelInfo neighborVoxelData;
	Core::Device *device = nullptr;
	bool isFirstMesh = false;
};

struct MeshResult
{
	glm::ivec3 chunkCoord;
	std::vector<Core::Vertex> verticies;
	std::vector<u32> indices;
	bool isFirstMesh = false;
};