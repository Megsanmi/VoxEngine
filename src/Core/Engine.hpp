#pragma once
#include "Window.hpp"
#include "../Render/renderer.hpp"
#include "../Render/Camera.hpp"
#include "../Resources/ResourceManager.hpp"
#include "../UI/UIManager.hpp"
#include "../UI/UIinspector.hpp" 

class Engine {
public:
    bool Init();
    void Update();
    void Shutdown();

    bool IsRunning() const;

private:
    Window window;
    Renderer renderer;
    ResourceManager resourceManager;
    Camera camera;
    UIManager uiManager;
    
    bool isRunning = false;
    uint32_t frameIndex = 0;
    float dt = 0.0f;
    double lastTime = 0.0;

    float fpsTimer = 0.0f;
    int frameCount = 0;
};