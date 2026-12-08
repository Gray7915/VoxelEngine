#pragma once

#include "World/VoxelData.hpp"
#include "utils/types.hpp"

namespace World
{
    class Chunk
    {
    public:
        Chunk() = default;
        ~Chunk() = default;

        void setVoxelData(VoxelData data) { this->voxelData = data; }
        VoxelData getVoxelData() { return voxelData; }

        void setCoordinate(ivec3 coordinate) { coordinate = coordinate; }
        ivec3 getCoordinate() { return coordinate; }

        u32 addToRevisionCounter() { revisionCounter += 1; }

    private:
        u32 revisionCounter;
        ivec3 coordinate;
        VoxelData voxelData;
    }
}