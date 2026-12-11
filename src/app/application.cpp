#include "application.hpp"
#include <iostream>

bool App::init(){
    std::cout << "app initalised\n";

    if (!renderer.init()) {
        return false;
    }

    return true;
}

void App::run(){
    std::cout << "app running\n";
    renderer.run();
}

App::~App(){
    std::cout << "app finished\n";
    renderer.cleanup();
}