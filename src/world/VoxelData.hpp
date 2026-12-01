#pragma once
#include <cstdint>
#include <vector>
#include <iostream>

#include "World/voxel.hpp"
#include "utils/types.hpp"
#include "utils/Constants.hpp"
namespace World
{
    class VoxelData
    {
    public:
        static constexpr int WIDTH = Constants::CHUNK_WIDTH;
        static constexpr int HEIGHT = Constants::CHUNK_HEIGHT;
        static constexpr int DEPTH = Constants::CHUNK_DEPTH;
        static constexpr int VOLUME = Constants::CHUNK_VOLUME;

        void allocate(Voxel fillValue = Voxel{0, {0, 0, 0}})
        {
            blocks.assign(VOLUME, fillValue);
        }

        bool isGenerated() const
        {
            return !blocks.empty();
        }

        BlockId get(int x, int y, int z) const
        {
            assert(x >= 0 && x < WIDTH);
            assert(y >= 0 && y < HEIGHT);
            assert(z >= 0 && z < DEPTH);

            int i = blocks[index(x, y, z)].blockID;
            return i;
        }

        inline const Voxel &getVoxel(int x, int y, int z) const
        {
            return blocks[index(x, y, z)];
        }

        void set(int x, int y, int z, BlockId id)
        {
            blocks[index(x, y, z)].blockID = id;
        }

        void setVoxelData(int x, int y, int z, Voxel voxel)
        {
            blocks[index(x, y, z)] = voxel;
        }

    private:
        static int index(int x, int y, int z)
        {
            return x + WIDTH * (z + DEPTH * y);
        }

        std::vector<Voxel> blocks;
    };
}
