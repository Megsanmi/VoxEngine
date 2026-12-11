#pragma once
#include <iostream>
#include <vector>
#include <cstring>
#include <glm/glm.hpp>

struct Materials {
    uint32_t materials[256];
};

struct VoxelMap {
    glm::uvec3 size{ 0 };
    std::vector<uint8_t> data;

    VoxelMap() = default;

    VoxelMap(glm::ivec3 s)
    {
        size = glm::uvec3(glm::max(s, glm::ivec3(0)));
        data.assign(static_cast<size_t>(size.x) * size.y * size.z, 0);
    }

    size_t GetIndex(uint32_t x, uint32_t y, uint32_t z) const
    {
        return static_cast<size_t>(z) * size.y * size.x + static_cast<size_t>(y) * size.x + static_cast<size_t>(x);
    }

    bool InBounds(glm::uvec3 pos) const
    {
        return pos.x < size.x && pos.y < size.y && pos.z < size.z;
    }

    uint8_t GetVoxel(glm::uvec3 pos) const
    {
        if (!InBounds(pos)) return 0;
        return data[GetIndex(pos.x, pos.y, pos.z)];
    }

    bool SetVoxel(glm::uvec3 pos, uint8_t id)
    {
        if (!InBounds(pos)) return false;
        data[GetIndex(pos.x, pos.y, pos.z)] = id;
        return true;
    }
};
