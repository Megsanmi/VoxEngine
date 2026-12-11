#pragma once
#include <unordered_map>
#include <glm/glm.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/hash.hpp>
#include <glm/gtc/noise.hpp>
#include "../Resources/ResourceManager.hpp"

struct TerrainChunkInfo {
    uint32_t modelId;
    uint32_t entityId;
    glm::ivec3 chunkCoord; // Мировые координаты чанка (например, 0, 0, 0)
};

class Terrain {
public:
    uint32_t paletteTerrain = 0;

    Terrain(ResourceManager& resManager, int chunkSize = 32, float voxelSize = 0.1f)
        : resourceManager(resManager), chunkSize(chunkSize), voxelSize(voxelSize) {
    }
    void Init() {
        paletteTerrain = resourceManager.CreatePalette({
            0x00000000, // 0 — Пустой (воздух)
            0xFF00FF00, // 1 — Трава
            0xFF808080, // 2 — Камень
            0xFF964B00, // 3 — Земля
            0xFFFFFFFF, // 4 — Снег
			}); 
	}   

    // Генерация или подгрузка чанка по его координатам в сетке чанков
    void LoadChunk(glm::ivec3 chunkCoord) {
        if (chunks.find(chunkCoord) != chunks.end()) return; // Уже загружен

        // 1. Создаем воксельную модель чанка
        VoxelModel chunkModel(glm::uvec3(chunkSize, chunkSize, chunkSize));
		chunkModel.palleteId = paletteTerrain;  


        bool hasVoxels = FillChunkData(chunkCoord, chunkModel);
        if (!hasVoxels) return; // Пустой чанк воздуха, можно не грузить

        // 2. Регистрируем модель в менеджере и отправляем на GPU
        uint32_t modelId = RegisterModelToResourceManager(chunkModel);
        std::cout << "model id " << modelId;
        // 3. Вычисляем мировую позицию чанка с учетом размера вокселя (10 см = 0.1м)
        glm::vec3 worldPos = glm::vec3(
            chunkCoord.x * chunkSize * voxelSize,
            chunkCoord.y * chunkSize * voxelSize,
            chunkCoord.z * chunkSize * voxelSize
        );

        // 4. Спавним сущность на сцене через ResourceManager
        // Масштаб передаем 0.1f, чтобы воксели были по 10 см
        uint32_t entityId = resourceManager.SpawnEntity(modelId, worldPos, glm::vec3(0.0f), glm::vec3(voxelSize));

        // 5. Сохраняем в карту чанков
        chunks[chunkCoord] = { modelId, entityId, chunkCoord };
    }

    // Выгрузка чанка (когда игрок отошел далеко)
    void UnloadChunk(glm::ivec3 chunkCoord) {
        auto it = chunks.find(chunkCoord);
        if (it == chunks.end()) return;

        // Здесь можно добавить удаление Entity из ResourceManager, если в нем появится метод RemoveEntity
        // resourceManager.RemoveEntity(it->second.entityId);

        chunks.erase(it);
    }

    const std::unordered_map<glm::ivec3, TerrainChunkInfo>& GetChunks() const { return chunks; }

private:
    ResourceManager& resourceManager;
    int chunkSize;
    float voxelSize;
    std::unordered_map<glm::ivec3, TerrainChunkInfo> chunks;

    // Логика процедурного наполнения вокселей чанка (шум Перлина)
    bool FillChunkData(glm::ivec3 chunkCoord, VoxelModel& chunkModel) {
        bool hasVoxels = false;

        // Мировые координаты вокселей для этого чанка
        int startX = chunkCoord.x * chunkSize;
        int startY = chunkCoord.y * chunkSize;
        int startZ = chunkCoord.z * chunkSize;

        for (int localZ = 0; localZ < chunkSize; ++localZ) {
            for (int localX = 0; localX < chunkSize; ++localX) {
                int worldX = startX + localX;
                int worldZ = startZ + localZ;

                // Базовый 2D шум для высоты рельефа
                float noiseVal = glm::perlin(glm::vec2(worldX * 0.02f, worldZ * 0.02f));
                int surfaceHeight = 32 + static_cast<int>(noiseVal * 15.0f); // Высота в вокселях

                for (int localY = 0; localY < chunkSize; ++localY) {
                    int worldY = startY + localY;

                    uint8_t voxelId = 0;
                    if (worldY < surfaceHeight) {
                        voxelId = (worldY == surfaceHeight - 1) ? 1 : 2; // 1 — Трава сверху, 2 — Камень под ней
                    }

                    if (voxelId != 0) {
                        chunkModel.voxels.SetVoxel(glm::uvec3(localX, localY, localZ), voxelId);
                        hasVoxels = true;
                    }
                }
            }
        }
        return hasVoxels;
    }

    // Регистрация VoxelModel через ResourceManager (внутренний метод или расширение менеджера)
    uint32_t RegisterModelToResourceManager(VoxelModel& model) {
        // Поскольку в ResourceManager приватный массив объектов, 
        // нам нужно либо передать метод создания, либо добавить метод AddCustomModel в ResourceManager.
        // Сейчас покажем, как это элегантно сделать.
        return resourceManager.RegisterCustomModel(model);
    }
};