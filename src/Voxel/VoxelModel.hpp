#pragma once
#include <glad/glad.h>
#include "voxels.hpp"

class VoxelModel {
public:
    uint32_t palleteId = 0;
    VoxelMap voxels;
    GLuint texture3D = 0;

    VoxelModel() : voxels(glm::uvec3(1)) {}

    VoxelModel(glm::ivec3 size) : voxels(size) {}
};
