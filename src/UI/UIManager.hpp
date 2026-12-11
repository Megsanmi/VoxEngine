#pragma once
#include <vector>
#include <memory>
#include <algorithm>
#include "UIWindow.hpp"

class UIManager {
public:
    // Добавить окно в менеджер (передаем через умный указатель)
    template<typename T, typename... Args>
    T* AddWindow(Args&&... args) {
        auto window = std::make_unique<T>(std::forward<Args>(args)...);
        T* ptr = window.get();
        windows.push_back(std::move(window));
        return ptr;
    }

    // Отрисовать все открытые окна
    void DrawAll() {
        for (auto& window : windows) {
            if (window->IsOpen()) {
                window->Draw();
            }
        }
    }

    // Очистка при выходе
    void Shutdown() {
        windows.clear();
    }

private:
    std::vector<std::unique_ptr<UIWindow>> windows;
};