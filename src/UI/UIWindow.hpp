#pragma once
#include <string>
#include <imgui.h>

class UIWindow {
public:
    UIWindow(const std::string& name, bool isOpen = true)
        : windowName(name), isOpen(isOpen) {
    }

    virtual ~UIWindow() = default;

    // Чисто виртуальный метод, который каждый дочерний класс переопределяет под свой UI
    virtual void Draw() = 0;

    bool IsOpen() const { return isOpen; }
    void SetOpen(bool open) { isOpen = open; }
    const std::string& GetName() const { return windowName; }

protected:
    std::string windowName;
    bool isOpen;
};