#pragma once
#include <cstdint>
#include <vector>
#include <iostream>
#include <assert.h>

#include "World/voxel.hpp"
#include "utils/types.hpp"
#include "utils/Constants.hpp"
namespace World
{
    class NeighborVoxelInfo
    {
    public:
        static constexpr int WIDTH = Constants::NEIGHBOR_CHUNK_WIDTH;
        static constexpr int HEIGHT = Constants::NEIGHBOR_CHUNK_HEIGHT;
        static constexpr int DEPTH = Constants::NEIGHBOR_CHUNK_DEPTH;
        static constexpr int VOLUME = Constants::NEIGHBOR_CHUNK_VOLUME;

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

        Voxel getVoxel(int x, int y, int z) const
        {
            assert(x >= 0 && x < WIDTH);
            assert(y >= 0 && y < HEIGHT);
            assert(z >= 0 && z < DEPTH);

            int i = blocks[index(x, y, z)].blockID;
            return blocks[index(x, y, z)];
        }

        void set(int x, int y, int z, BlockId id)
        {
            assert(!blocks.empty());
            assert(index(x, y, z) < blocks.size());
            blocks[index(x, y, z)].blockID = id;
        }

    private:
        static int index(int x, int y, int z)
        {
            return x + WIDTH * (z + DEPTH * y);
        }
        std::vector<Voxel> blocks;
    };
}
