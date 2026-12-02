#pragma once
#include "rendering/device.hpp"
#include "utils/types.hpp"
#include "world/Generation/ChunkGen.hpp"
#include "world/Generation/ChunkMesh.hpp"
#include "utils/JobTypes.hpp"
#include "BlockRegistrySetup.hpp"
namespace World
{
	class Area
	{
	public:
		static const int MinMaxOffset = 10;

		Area();
		Area(Core::Device &Device);
		~Area();
		Area(const Area &) = delete;
		Area &operator=(const Area &) = delete;

		void updateArea();

		vec3 areaCenter;

		Chunk chunk;

	private:
		Core::Device &device;
		ChunkGen chunkGen;
		ChunkMesh chunkMesh;
	};
}