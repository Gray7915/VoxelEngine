#include "ChunkGen.hpp"
#include <algorithm>
#include <glm/glm.hpp>

namespace World
{
	ChunkGen::ChunkGen() {};

	VoxelData ChunkGen::generateTerrain(ivec3 chunkCood)
	{
		VoxelData data{};
		data.allocate();
		runTerrainPass(data, chunkCood);
	}

	void ChunkGen::runTerrainPass(VoxelData &data, ivec3 chunkCood)
	{
		ivec3 chunkCoord = chunkCoord;
		ivec3 worldPos = chunkCoord * 16;
		for (int x = 0; x < VoxelData::WIDTH; x++)
			for (int z = 0; z < VoxelData::DEPTH; z++)
			{
				int surfaceHeight = groundNoise->sample(vec2(x, z), 234532);
				for (int y = 0; y < VoxelData::HEIGHT; y++)
				{
					if (y == surfaceHeight)
						data.set(x, y, z, Blocks::BlockRegistry::Get().GetBlockIDByName("grass"));
					else if (y < surfaceHeight && y > surfaceHeight - 5)
						data.set(x, y, z, Blocks::BlockRegistry::Get().GetBlockIDByName("dirt"));
					else if (y < surfaceHeight - 5)
						data.set(x, y, z, Blocks::BlockRegistry::Get().GetBlockIDByName("stone"));
				}
			}
	}
}