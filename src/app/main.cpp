#include <iostream>
#include "application.hpp"

int main(int, char**){
    App app;

    if (app.init()) {
        app.run();    
    }

}
