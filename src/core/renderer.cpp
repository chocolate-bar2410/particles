#include "renderer.hpp"

bool Renderer::init(){
    std::cout << "Renderer initalised\n";

    return true;
}

void Renderer::run(){
    std::cout << "Renderer running\n";
}

void Renderer::cleanup(){
    std::cout << "Renderer finished\n";
}