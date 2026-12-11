#include "ResourceManager.hpp"
#include <algorithm>
#include <map>

#define OGT_VOX_IMPLEMENTATION
#include "ogt_vox.h"

void ResourceManager::Init()
{
    glGenBuffers(1, &materialSSBO);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, materialSSBO);
    glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(Materials) * 256, nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);

    glGenBuffers(1, &entitySSBO);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, entitySSBO);
    glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(GpuEntityMeta) * 4096, nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}

void ResourceManager::Shutdown()
{
    for (auto& [id, model] : models) {
        if (model.texture3D != 0) {
            glDeleteTextures(1, &model.texture3D);
            model.texture3D = 0;
        }
    }
    models.clear();
    batches.clear();

    if (materialSSBO != 0) {
        glDeleteBuffers(1, &materialSSBO);
        materialSSBO = 0;
    }
    if (entitySSBO != 0) {
        glDeleteBuffers(1, &entitySSBO);
        entitySSBO = 0;
    }
}

uint32_t ResourceManager::LoadVox(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        std::cout << "Failed to open file: " << path << std::endl;
        return 0;
    }

    file.seekg(0, std::ios::end);
    size_t fileSize = file.tellg();
    file.seekg(0, std::ios::beg);

    std::vector<uint8_t> buffer(fileSize);
    file.read(reinterpret_cast<char*>(buffer.data()), fileSize);

    const ogt_vox_scene* scene = ogt_vox_read_scene(buffer.data(), static_cast<uint32_t>(buffer.size()));
    if (!scene) return 0;

    const auto& instance = scene->instances[0];
    const auto* model = scene->models[instance.model_index];

    glm::ivec3 mapMin(INT_MAX);
    glm::ivec3 mapMax(INT_MIN);
    bool hasVoxel = false;

    for (int z = 0; z < model->size_z; z++)
    {
        for (int y = 0; y < model->size_y; y++)
        {
            for (int x = 0; x < model->size_x; x++)
            {
                int idx = x + y * model->size_x + z * model->size_x * model->size_y;
                if (model->voxel_data[idx] == 0) continue;

                hasVoxel = true;
                glm::ivec3 currentPos(x, z, y);
                mapMin = glm::min(mapMin, currentPos);
                mapMax = glm::max(mapMax, currentPos);
            }
        }
    }

    if (!hasVoxel) {
        ogt_vox_destroy_scene(scene);
        return 0;
    }

    glm::ivec3 modelSize = mapMax - mapMin + glm::ivec3(1);
    VoxelModel obj(modelSize);

    Materials palette{};
    for (int p = 0; p < 256; ++p)
    {
        const ogt_vox_rgba& c = scene->palette.color[p];
        palette.materials[p] =
            (static_cast<uint32_t>(c.a) << 24) |
            (static_cast<uint32_t>(c.b) << 16) |
            (static_cast<uint32_t>(c.g) << 8) |
            static_cast<uint32_t>(c.r);
    }

    obj.palleteId = CreatePalette(palette);

    for (int z = 0; z < model->size_z; z++)
    {
        for (int y = 0; y < model->size_y; y++)
        {
            for (int x = 0; x < model->size_x; x++)
            {
                int idx = x + y * model->size_x + z * model->size_x * model->size_y;
                uint8_t voxelId = model->voxel_data[idx];
                if (voxelId == 0) continue;

                glm::ivec3 p = glm::ivec3(x, z, y) - mapMin;
                obj.voxels.SetVoxel(glm::uvec3(p.x, p.y, p.z), voxelId);
            }
        }
    }

    ogt_vox_destroy_scene(scene);
    return RegisterCustomModel(obj);
}

uint32_t ResourceManager::RegisterCustomModel(VoxelModel& model)
{
    uint32_t modelId = nextModelId++;
    models[modelId] = std::move(model);

    if (!LoadToGPU(models[modelId])) {
        models.erase(modelId);
        return 0;
    }

    return modelId;
}

uint32_t ResourceManager::CreatePalette(const Materials& palette)
{
    materials.push_back(palette);
    uint32_t paletteIndex = static_cast<uint32_t>(materials.size() - 1);

    glBindBuffer(GL_SHADER_STORAGE_BUFFER, materialSSBO);
    glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, materials.size() * sizeof(Materials), materials.data());
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);

    return paletteIndex;
}

bool ResourceManager::LoadToGPU(VoxelModel& object)
{
    const uint32_t sx = object.voxels.size.x;
    const uint32_t sy = object.voxels.size.y;
    const uint32_t sz = object.voxels.size.z;

    if (sx == 0 || sy == 0 || sz == 0 || object.voxels.data.empty()) {
        return false;
    }

    if (object.texture3D == 0) {
        glGenTextures(1, &object.texture3D);
    }

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glBindTexture(GL_TEXTURE_3D, object.texture3D);

    glTexImage3D(
        GL_TEXTURE_3D,
        0,
        GL_R8UI,
        static_cast<GLsizei>(sx),
        static_cast<GLsizei>(sy),
        static_cast<GLsizei>(sz),
        0,
        GL_RED_INTEGER,
        GL_UNSIGNED_BYTE,
        object.voxels.data.data()
    );

    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    glBindTexture(GL_TEXTURE_3D, 0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    return true;
}

uint32_t ResourceManager::SpawnEntity(uint32_t modelId, glm::vec3 pos, glm::vec3 rot, glm::vec3 scale)
{
    if (models.find(modelId) == models.end()) {
        std::cerr << "[ERROR] Trying to spawn invalid modelId: " << modelId << std::endl;
        return UINT32_MAX;
    }

    uint32_t entityId = nextEntityId++;
    Entity ent;
    ent.modelId = modelId;
    ent.position = pos;
    ent.rotation = rot;
    ent.scale = scale;
    ent.paletteIndex = models[modelId].palleteId;

    activeEntities[entityId] = ent;
    return entityId;
}

void ResourceManager::UpdateEntityTransform(uint32_t entityId, glm::vec3 pos, glm::vec3 rot, glm::vec3 scale)
{
    auto it = activeEntities.find(entityId);
    if (it != activeEntities.end()) {
        it->second.position = pos;
        it->second.rotation = rot;
        it->second.scale = scale;
    }
}

void ResourceManager::UploadEntitiesToGPU()
{
    batches.clear();

    std::map<uint32_t, std::vector<const Entity*>> groupedByModel;
    for (const auto& [id, ent] : activeEntities)
    {
        auto modelIt = models.find(ent.modelId);
        if (modelIt == models.end() || modelIt->second.texture3D == 0) continue;
        groupedByModel[ent.modelId].push_back(&ent);
    }

    std::vector<GpuEntityMeta> gpuMetas;
    gpuMetas.reserve(activeEntities.size());

    for (const auto& [modelId, ents] : groupedByModel)
    {
        const VoxelModel& model = models.at(modelId);
        uint32_t startIdx = static_cast<uint32_t>(gpuMetas.size());

        for (const Entity* ent : ents)
        {
            glm::mat4 transform = glm::mat4(1.0f);
            transform = glm::translate(transform, ent->position);
            transform = glm::rotate(transform, glm::radians(ent->rotation.x), glm::vec3(1, 0, 0));
            transform = glm::rotate(transform, glm::radians(ent->rotation.y), glm::vec3(0, 1, 0));
            transform = glm::rotate(transform, glm::radians(ent->rotation.z), glm::vec3(0, 0, 1));
            transform = glm::scale(transform, ent->scale);

            GpuEntityMeta meta;
            meta.invModelMatrix = glm::inverse(transform);
            meta.sizeAndPalette = glm::ivec4(glm::ivec3(model.voxels.size), static_cast<int>(ent->paletteIndex));
            meta.extra = glm::ivec4(0);

            gpuMetas.push_back(meta);
        }

        batches.push_back(ModelBatch{
            modelId,
            model.texture3D,
            startIdx,
            static_cast<uint32_t>(ents.size())
            });
    }

    if (gpuMetas.empty()) return;

    glBindBuffer(GL_SHADER_STORAGE_BUFFER, entitySSBO);
    glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, gpuMetas.size() * sizeof(GpuEntityMeta), gpuMetas.data());
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}
