#pragma once
#include "core/renderer.hpp"


class App {
    private:
    Renderer renderer;

    public:
    bool init();
    void run();
    ~App();
};