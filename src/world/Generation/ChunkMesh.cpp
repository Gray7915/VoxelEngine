#include <iostream>
#include <optional>
#include "World/Generation/ChunkMesh.hpp"
#include "World/Blocks/BlockRegistry.hpp"
// #include "World/Blocks/ConnectedBlock.hpp"
// #include "World/Blocks/StagedBlock.hpp"
#include "World/Blocks/CreateVoxel.hpp"
#include "World/Blocks/VoxelEmitter.hpp"
#include "World/Blocks/WorldVoxelContext.hpp"
#include "rendering/device.hpp"

namespace World
{
	ChunkMesh::ChunkMesh(Core::Device &device) : device(device)
	{
	}

	void ChunkMesh::getMesh()
	{
		
	}
}