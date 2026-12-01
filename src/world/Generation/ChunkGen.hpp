#include "World/Generation/noise.hpp"
#include "World/VoxelData.hpp"
#include "utils/types.hpp"
#include "World/Blocks/BlockRegistry.hpp"
namespace World
{
	class ChunkGen
	{
	public:
		ChunkGen();
		~ChunkGen();

		VoxelData generateTerrain(ivec3 chunkCood);

	private:
		void runTerrainPass(VoxelData &data, ivec3 chunkCood);
		Octave *groundNoise;
		
	};
}