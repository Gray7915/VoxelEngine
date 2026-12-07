#include "Area.hpp"
#include "rendering/device.hpp"

namespace World
{
	Area::~Area() = default;
	/*
		- Setup unordered map of chunks that generate outward from the camera position.
		- Have a set of flags for a chunk that denote generating, waiting for meshing, ect
		- Have render distance variable

	*/
	Area::Area(Core::Device &device) : device(device), chunkMesh(device)
	{
		chunk.voxelData.allocate();
		chunk.setVoxelData(chunkGen.generateTerrain(ivec3(1, 1, 1)));
		chunk.neighborVoxelData.allocate();
		MeshJob job{.chunkCoord = ivec3(0, 0, 0), .worldOffset = ivec3(0, 0, 0), .voxelData = chunk.voxelData, .neighborVoxelData = chunk.neighborVoxelData, .isFirstMesh = true};
		MeshResult result = chunkMesh.getMesh(job);
		chunk.indicies = result.indices;
		chunk.verticies = result.verticies;
		std::cout << "indicies = " << chunk.indicies.size() << " verticies = " << chunk.verticies.size() << '\n';
	}

	void Area::updateArea(ivec3 playerPosition)
	{
		for (auto chunk = loadedChunks.begin(); chunk != loadedChunks.end();)
		{
			ivec3 chunkPosition = chunk->first;
			if (playerPosition.x + horiztonalLoadDistance > chunkPosition.x ||
				playerPosition.y + verticalLoadDistance > chunkPosition.y ||
				playerPosition.z + horiztonalLoadDistance > chunkPosition.z){
					//chunk go bye bye, gotten get deletion queue in device going first though
				}
		}
	}
}