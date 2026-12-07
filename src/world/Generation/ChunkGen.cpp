#include "ChunkGen.hpp"
#include <algorithm>
#include <glm/glm.hpp>

namespace World
{

	ChunkGen::ChunkGen() : groundNoise(5, 5, 0.5f) {};

	ChunkGen::~ChunkGen() = default;

	VoxelData ChunkGen::generateTerrain(ivec3 chunkCood)
	{
		VoxelData data{};
		data.allocate();
		runTerrainPass(data, chunkCood);
		return data;
	}

	void ChunkGen::runTerrainPass(VoxelData &data, ivec3 chunkCood)
	{
		ivec3 chunkCoord = chunkCood;
		ivec3 worldPos = chunkCoord * 16;
		for (int x = 0; x < VoxelData::WIDTH; x++)
			for (int z = 0; z < VoxelData::DEPTH; z++)
			{
				float noiseValue = groundNoise.sample(vec2(worldPos.x + x, worldPos.z + z) * 0.01f, 234532);

				int surfaceHeight = 32 + (int)(noiseValue * 20.0f);
				// std::cout << "surface height " << surfaceHeight << '\n';
				for (int y = 0; y < VoxelData::HEIGHT; y++)
				{
					if (y == surfaceHeight)
					{
						data.set(x, y, z, Blocks::BlockRegistry::Get().GetBlockIDByName("grass"));
						// std::cout << "set grass block id = " << data.get(x, y, z) << '\n';
					}
					else if (y < surfaceHeight && y >= surfaceHeight - 5)
					{
						data.set(x, y, z, Blocks::BlockRegistry::Get().GetBlockIDByName("dirt"));
						// std::cout << "set dirt" << '\n';
					}
					else if (y < surfaceHeight - 5)
					{
						data.set(x, y, z, Blocks::BlockRegistry::Get().GetBlockIDByName("stone"));
						// std::cout << "set stone" << '\n';
					}
				}
			}
	}
}