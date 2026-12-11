#pragma once
#include "UIWindow.hpp"
#include "../Resources/ResourceManager.hpp"
#include <imgui.h>
#include <string>
#include <vector>

class InspectorWindow : public UIWindow {
public:
    InspectorWindow(ResourceManager& resManager)
        : UIWindow("Inspector"), resourceManager(resManager) {
    }

    void Draw() override {
        if (!isOpen) return;

        if (ImGui::Begin(windowName.c_str(), &isOpen)) {
            ImGui::TextDisabled("Voxel Engine Entity Inspector");
            ImGui::Separator();

            auto& entities = resourceManager.GetActiveEntities();

            // --- —≈ ÷»я 1: —павнер новых Entity ---
            if (ImGui::CollapsingHeader("Spawn New Entity", ImGuiTreeNodeFlags_DefaultOpen)) {
                const auto& models = resourceManager.GetModels();
                if (models.empty()) {
                    ImGui::TextColored(ImVec4(1, 0.5f, 0, 1), "No models loaded in ResourceManager!");
                }
                else {
                    static int selectedModelIdx = 0;
                    std::vector<uint32_t> modelIds;
                    for (const auto& [id, _] : models) {
                        modelIds.push_back(id);
                    }

                    if (selectedModelIdx >= static_cast<int>(modelIds.size())) {
                        selectedModelIdx = 0;
                    }

                    std::string comboLabel = "Model ID: " + std::to_string(modelIds[selectedModelIdx]);
                    if (ImGui::BeginCombo("Select Model", comboLabel.c_str())) {
                        for (size_t n = 0; n < modelIds.size(); n++) {
                            const bool isSelected = (selectedModelIdx == static_cast<int>(n));
                            std::string itemText = "Model #" + std::to_string(modelIds[n]);
                            if (ImGui::Selectable(itemText.c_str(), isSelected)) {
                                selectedModelIdx = static_cast<int>(n);
                            }
                            if (isSelected) {
                                ImGui::SetItemDefaultFocus();
                            }
                        }
                        ImGui::EndCombo();
                    }

                    static float spawnPos[3] = { 0.0f, 0.0f, 0.0f };
                    ImGui::DragFloat3("Spawn Pos", spawnPos, 0.5f);

                    if (ImGui::Button("Spawn Entity", ImVec2(-1, 0))) {
                        uint32_t spawnedId = resourceManager.SpawnEntity(
                            modelIds[selectedModelIdx],
                            glm::vec3(spawnPos[0], spawnPos[1], spawnPos[2])
                        );
                        selectedEntityId = static_cast<int32_t>(spawnedId);
                    }
                }
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            // --- —≈ ÷»я 2: —писок сущностей в сцене ---
            // »справлено: используем безопасный %d через приведение к int вместо %size_t
            ImGui::Text("Active Entities Count: %d", static_cast<int>(entities.size()));

            int entityToDelete = -1;

            if (ImGui::BeginChild("EntityList", ImVec2(0, 180), true)) {
                for (auto& [id, ent] : entities) {
                    std::string label = "Entity #" + std::to_string(id) + " (Model " + std::to_string(ent.modelId) + ")";

                    bool isSelected = (selectedEntityId == static_cast<int32_t>(id));
                    if (ImGui::Selectable(label.c_str(), isSelected)) {
                        selectedEntityId = static_cast<int32_t>(id);
                    }

                    if (ImGui::BeginPopupContextItem()) {
                        if (ImGui::MenuItem("Delete Entity")) {
                            entityToDelete = static_cast<int>(id);
                        }
                        ImGui::EndPopup();
                    }
                }
            }
            ImGui::EndChild();

            if (entityToDelete != -1) {
                entities.erase(entityToDelete);
                if (selectedEntityId == entityToDelete) {
                    selectedEntityId = -1;
                }
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            // --- —≈ ÷»я 3: –едактирование Transform выбранной Entity ---
            if (selectedEntityId != -1 && entities.find(selectedEntityId) != entities.end()) {
                Entity& ent = entities[selectedEntityId];

                ImGui::TextColored(ImVec4(0.2f, 0.8f, 1.0f, 1.0f), "Editing Entity #%d", selectedEntityId);

                bool changed = false;

                float pos[3] = { ent.position.x, ent.position.y, ent.position.z };
                if (ImGui::DragFloat3("Position", pos, 0.5f)) {
                    ent.position = glm::vec3(pos[0], pos[1], pos[2]);
                    changed = true;
                }

                float rot[3] = { ent.rotation.x, ent.rotation.y, ent.rotation.z };
                if (ImGui::DragFloat3("Rotation", rot, 1.0f, -360.0f, 360.0f)) {
                    ent.rotation = glm::vec3(rot[0], rot[1], rot[2]);
                    changed = true;
                }

                float scale[3] = { ent.scale.x, ent.scale.y, ent.scale.z };
                if (ImGui::DragFloat3("Scale", scale, 0.05f, 0.01f, 100.0f)) {
                    ent.scale = glm::vec3(scale[0], scale[1], scale[2]);
                    changed = true;
                }

                int palette = static_cast<int>(ent.paletteIndex);
                if (ImGui::InputInt("Palette Index", &palette)) {
                    ent.paletteIndex = static_cast<uint32_t>(glm::clamp(palette, 0, 255));
                    changed = true;
                }

                if (changed) {
                    resourceManager.UpdateEntityTransform(selectedEntityId, ent.position, ent.rotation, ent.scale);
                }

                ImGui::Spacing();
                if (ImGui::Button("Delete Selected Entity", ImVec2(-1, 0))) {
                    entities.erase(selectedEntityId);
                    selectedEntityId = -1;
                }
            }
            else {
                ImGui::TextDisabled("Select an entity from the list above to edit transforms.");
            }
        }
        ImGui::End();
    }

private:
    ResourceManager& resourceManager;
    int32_t selectedEntityId = -1;
};