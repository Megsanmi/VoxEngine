#include "Engine.hpp"
#include <imgui_impl_opengl3.h>
#include <imgui_impl_glfw.h>
#include "../Game/Terrain.hpp"

bool Engine::Init()
{
    if (!window.Init())
        return false;

    renderer.window = &window;
    renderer.Init();

    resourceManager.Init();

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window.glfwWindow, true);
    ImGui_ImplOpenGL3_Init("#version 430 core");

    uiManager.AddWindow<InspectorWindow>(resourceManager);

    Terrain terrain(resourceManager, 32, 0.1f);

    resourceManager.LoadVox("assets/earth.vox");
    resourceManager.LoadVox("assets/castle.vox");

    terrain.Init();
    for (int x = 0;x < 5;x++) {
        for (int y = 0;y < 5;y++) {
            for (int z = 0;z < 5;z++) {
                resourceManager.SpawnEntity(1, glm::vec3(x * 10, y * 10, z * 10), glm::vec3(0.0f), glm::vec3(0.1f));
            }
        }
    }

    lastTime = glfwGetTime();
    isRunning = true;
    return true;
}

bool Engine::IsRunning() const
{
    return isRunning && !window.ShouldClose();
}

void Engine::Update()
{
    double currentTime = glfwGetTime();
    dt = static_cast<float>(currentTime - lastTime);
    lastTime = currentTime;

    frameCount++;
    fpsTimer += dt;
    if (fpsTimer >= 1.0f) {
        std::cout << "FPS: " << frameCount << " | Frame Time: " << (fpsTimer / frameCount) * 1000.0f << " ms" << std::endl;
        frameCount = 0;
        fpsTimer = 0.0f;
    }

    camera.Update(dt, window.glfwWindow);

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    resourceManager.UploadEntitiesToGPU();
    resourceManager.BindEntities(3);
    resourceManager.BindMaterials(2);

    renderer.compShader->use();
    renderer.compShader->setFloat("time", static_cast<float>(currentTime));
    renderer.compShader->setVec2("uResolution", glm::vec2(window.width * window.renderScale, window.height * window.renderScale));
    renderer.compShader->setMatrix4("viewMatrix", camera.view);
    renderer.compShader->setVec3("cameraPos", camera.GetPosition());
    renderer.compShader->setInt("u_FrameIndex", frameIndex);
    frameIndex++;

    renderer.drawFrame(resourceManager);

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    uiManager.DrawAll();

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    window.PollAndSwap();
}

void Engine::Shutdown()
{
    resourceManager.Shutdown();
    window.Shutdown();
}
