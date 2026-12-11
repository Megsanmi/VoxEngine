#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <unordered_map>
#include <vector>
#include <fstream>
#include "../Voxel/VoxelModel.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

struct GpuEntityMeta {
    glm::mat4 invModelMatrix;   // 64 байта
    glm::ivec4 sizeAndPalette;   // xyz Ч размер в воксел€х, w Ч индекс палитры
    glm::ivec4 extra;          // резерв
};

struct ModelBatch {
    uint32_t modelId = 0;
    GLuint texture3D = 0;
    uint32_t startIndex = 0;
    uint32_t count = 0;
};

struct Entity {
    uint32_t modelId;
    glm::vec3 position{ 0.0f };
    glm::vec3 rotation{ 0.0f };
    glm::vec3 scale{ 1.0f };
    uint32_t paletteIndex = 0;
};

class ResourceManager {
public:
    void Init();
    void Shutdown();

    uint32_t LoadVox(const std::string& path);
    uint32_t CreateProceduralModel();
    uint32_t CreatePalette(const Materials& palette);
    uint32_t RegisterCustomModel(VoxelModel& model);

    bool LoadToGPU(VoxelModel& object);

    // ”правление сущност€ми
    uint32_t SpawnEntity(uint32_t modelId, glm::vec3 pos, glm::vec3 rot = glm::vec3(0.0f), glm::vec3 scale = glm::vec3(0.1f));
    void UpdateEntityTransform(uint32_t entityId, glm::vec3 pos, glm::vec3 rot = glm::vec3(0.0f), glm::vec3 scale = glm::vec3(0.1f));
    void UploadEntitiesToGPU();

    void BindMaterials(GLuint bindingPoint = 2) const {
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, bindingPoint, materialSSBO);
    }

    void BindEntities(GLuint bindingPoint = 3) const {
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, bindingPoint, entitySSBO);
    }

    const std::vector<ModelBatch>& GetBatches() const { return batches; }
    const std::unordered_map<uint32_t, Entity>& GetActiveEntities() const { return activeEntities; }
    std::unordered_map<uint32_t, Entity>& GetActiveEntities() { return activeEntities; }
    const std::unordered_map<uint32_t, VoxelModel>& GetModels() const { return models; }

private:
    std::unordered_map<uint32_t, VoxelModel> models;
    std::vector<Materials> materials;
    std::vector<ModelBatch> batches;

    GLuint materialSSBO = 0;
    GLuint entitySSBO = 0;

    uint32_t nextModelId = 1; // 0 оставл€ем как invalid ID
    uint32_t nextEntityId = 0;
    std::unordered_map<uint32_t, Entity> activeEntities;
};
