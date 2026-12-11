#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>

class Window {
public:
    GLFWwindow* glfwWindow = nullptr;
    int width = 1920;
    int height = 1080;
    float renderScale = 1.0f;

    bool Init()
    {
        if (!glfwInit())
            return false;

        glfwWindow = glfwCreateWindow(width, height, "VoxelEngine", nullptr, nullptr);
        if (!glfwWindow)
        {
            glfwTerminate();
            return false;
        }

        glfwMakeContextCurrent(glfwWindow);

        if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
        {
            std::cout << "Failed to initialize GLAD" << std::endl;
            glfwTerminate();
            return false;
        }

        glEnable(GL_DEPTH_TEST);
        glfwSwapInterval(0);
        glViewport(0, 0, width, height);
        return true;
    }

    bool ShouldClose() const
    {
        return glfwWindowShouldClose(glfwWindow);
    }

    void PollAndSwap()
    {
        glfwPollEvents();
        glfwSwapBuffers(glfwWindow);
    }

    void Shutdown()
    {
        if (glfwWindow)
            glfwDestroyWindow(glfwWindow);
        glfwTerminate();
    }
};