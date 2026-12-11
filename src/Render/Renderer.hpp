#pragma once
#include "ShaderProgram.hpp"
#include "../Resources/ResourceManager.hpp"

class Renderer {
public:
    Window* window = nullptr;

    ShaderProgram* compShader = nullptr;
    ShaderProgram* shader = nullptr;

    float screenVertices[8] = {
       -1.0f, -1.0f,
        1.0f, -1.0f,
       -1.0f,  1.0f,
        1.0f,  1.0f,
    };

    GLuint quadVAO = 0;
    GLuint quadVBO = 0;
    GLuint screenTexture = 0;
    GLuint depthTexture = 0;

    int renderWidth = 1920;
    int renderHeight = 1080;

    bool Init()
    {
        renderWidth = static_cast<int>(window->width * window->renderScale);
        renderHeight = static_cast<int>(window->height * window->renderScale);

        glGenVertexArrays(1, &quadVAO);
        glGenBuffers(1, &quadVBO);

        glBindVertexArray(quadVAO);
        glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(screenVertices), screenVertices, GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
        glBindVertexArray(0);

        glGenTextures(1, &screenTexture);
        glBindTexture(GL_TEXTURE_2D, screenTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, renderWidth, renderHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, 0);

        glGenTextures(1, &depthTexture);
        glBindTexture(GL_TEXTURE_2D, depthTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, renderWidth, renderHeight, 0, GL_RED, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, 0);

        shader = new ShaderProgram("shaders/raymarchingV.glsl", "shaders/raymarchingF.glsl");
        compShader = new ShaderProgram("shaders/comp.glsl");

        return true;
    }

    void drawFrame(const ResourceManager& resources)
    {
        renderWidth = static_cast<int>(window->width * window->renderScale);
        renderHeight = static_cast<int>(window->height * window->renderScale);

        const auto& batches = resources.GetBatches();

        compShader->use();
        glBindImageTexture(0, screenTexture, 0, GL_FALSE, 0, GL_READ_WRITE, GL_RGBA8);
        glBindImageTexture(1, depthTexture, 0, GL_FALSE, 0, GL_READ_WRITE, GL_R32F);

        GLuint groupsX = (renderWidth + 15) / 16;
        GLuint groupsY = (renderHeight + 15) / 16;

        if (batches.empty())
        {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_3D, 0);
            compShader->setInt("uModelTex", 0);
            compShader->setInt("uBatchStart", 0);
            compShader->setInt("uBatchCount", 0);
            compShader->setInt("uClearScreen", 1);

            glDispatchCompute(groupsX, groupsY, 1);
            glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
        }
        else
        {
            for (size_t i = 0; i < batches.size(); ++i)
            {
                const ModelBatch& batch = batches[i];

                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_3D, batch.texture3D);
                compShader->setInt("uModelTex", 0);
                compShader->setInt("uBatchStart", static_cast<int>(batch.startIndex));
                compShader->setInt("uBatchCount", static_cast<int>(batch.count));
                compShader->setInt("uClearScreen", i == 0 ? 1 : 0);

                glDispatchCompute(groupsX, groupsY, 1);
                glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
            }
        }

        glBindTexture(GL_TEXTURE_3D, 0);

        shader->use();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, screenTexture);
        shader->setInt("screenTexture", 0);

        glBindVertexArray(quadVAO);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        glBindVertexArray(0);
    }
};
