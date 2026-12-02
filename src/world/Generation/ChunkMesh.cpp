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

	MeshResult ChunkMesh::getMesh(MeshJob &job)
	{
		MeshResult result{};
		result.chunkCoord = job.chunkCoord;

		Blocks::WorldVoxelContext ctx(job);
		Blocks::MeshOutput out{result.verticies, result.indices};

		for (int x = 0; x < VoxelData::WIDTH; x++)
			for (int z = 0; z < VoxelData::DEPTH; z++)
				for (int y = 0; y < VoxelData::HEIGHT; y++)
				{
					if (job.voxelData.get(x, y, z) != 0)
					{
						Blocks::emitVoxel(ctx, out, ivec3{x, y, z});
						// std::cout << "emitted voxel" << '\n';
					}
					// std::cout << "voxel data: " << job.voxelData.get(x, y, z) << '\n';
				}

		return result;
	}
}