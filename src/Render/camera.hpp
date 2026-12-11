#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <GLFW/glfw3.h>
#include <iostream>

class Camera
{
public:
    Camera();

    void Update(float dt);

    void SetPosition(const glm::vec3& pos);
    void SetRotation(const glm::vec3& rot);

    const glm::mat4& GetViewMatrix() const;
    const glm::mat4& GetProjectionMatrix() const;
    glm::vec3 GetPosition() const;

    void SetPerspective(float fov, float aspect, float nearP, float farP);
    void SetOrthographic(float left, float right, float bottom, float top, float nearP, float farP);
    glm::vec3 getForward() { return forward; };


    void Update(float dt, GLFWwindow* window)
    {
        // =========================
        // МЫШЬ
        // =========================
        
        //Блокировка мыши
        if (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS) {
            cursorLocked = true;
            firstMouse = true; // Сброс, чтобы камера не прыгала при возврате в игру
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        }
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            cursorLocked = false;
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        }

        double mouseX, mouseY;
        glfwGetCursorPos(window, &mouseX, &mouseY);

        if (firstMouse)
        {
            lastX = mouseX;
            lastY = mouseY;
            firstMouse = false;
        }

        double deltaX = mouseX - lastX;
        double deltaY = mouseY - lastY;

        lastX = mouseX;
        lastY = mouseY;

        if (cursorLocked)
        {
            rotation.y += static_cast<float>(deltaX) * sensitivity;
            rotation.x += static_cast<float>(deltaY) * sensitivity;

            // Не даём перевернуть камеру вверх ногами
            rotation.x = glm::clamp(rotation.x, -89.0f, 89.0f);
        }
        
        // =========================
        // НАПРАВЛЕНИЕ
        // =========================

        float yaw = glm::radians(rotation.y);
        float pitch = glm::radians(rotation.x);

        forward.x = cos(pitch) * sin(yaw);
        forward.y = sin(pitch);
        forward.z = cos(pitch) * cos(yaw);

        forward = glm::normalize(forward);


        // =========================
        // ДВИЖЕНИЕ
        // =========================

        glm::vec3 right = glm::normalize(
            glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f))
        );

        glm::vec3 up = glm::normalize(
            glm::cross(right, forward)
        );

        glm::vec3 movement(0.0f);

        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
            movement -= forward;

        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
            movement += forward;

        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
            movement += right;

        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
            movement -= right;

        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
            movement += up;

        if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
            movement -= up;


        // Нормализуем, чтобы WASD по диагонали не ускорял камеру
        if (glm::length(movement) > 0.0f)
            movement = glm::normalize(movement);

        position += movement * speed * dt;

        // =========================
        // MATRICES
        // =========================

        view = glm::lookAt(
            position,
            position + forward,
            glm::vec3(0.0f, 1.0f, 0.0f)
        );
    }

    glm::vec3 forward;
    glm::vec3 position;
    glm::vec3 rotation; 

    glm::mat4 view;
    glm::mat4 projection;

    float speed = 50.0f;
    float sensitivity = 0.1f;

    bool firstMouse = true;
    double lastX = 0.0;
    double lastY = 0.0;
    bool cursorLocked = true;
};