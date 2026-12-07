#pragma once

#include <unordered_map>

#include "rendering/device.hpp"
#include "utils/types.hpp"
#include "world/Generation/ChunkGen.hpp"
#include "world/Generation/ChunkMesh.hpp"
#include "utils/JobTypes.hpp"
#include "BlockRegistrySetup.hpp"
#include "utils/IVec3Hash.h"
namespace World
{
	class Area
	{
	public:
		Area();
		Area(Core::Device &Device);
		~Area();
		Area(const Area &) = delete;
		Area &operator=(const Area &) = delete;

		void updateArea(ivec3 playerPosition);

		void setHorizontalLoadDistance(u8 horizontalDistance) { horiztonalLoadDistance = horizontalDistance; }
		u8 getHorizontalLoadDistance() { return horiztonalLoadDistance; }

		void setVerticalLoadDistance(u8 verticalDistance) { verticalLoadDistance = verticalDistance; }
		u8 getVerticalLoadDistance() { return verticalLoadDistance; }

		vec3 areaCenter;

		Chunk chunk;

	private:
		Core::Device &device;
		ChunkGen chunkGen;
		ChunkMesh chunkMesh;

		std::unordered_map<ivec3, Chunk, util::IVec3Hash> loadedChunks;

		u8 horiztonalLoadDistance;
		u8 verticalLoadDistance;
	};
}