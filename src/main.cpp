#include "Core/Engine.hpp"

int main()
{
    Engine engine;
    if (!engine.Init())
    {
        return -1;
    }

    while (engine.IsRunning())
    {
        engine.Update();
    }

    engine.Shutdown();
    return 0;
}