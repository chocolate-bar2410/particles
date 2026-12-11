cmake_minimum_required(VERSION 3.10.0)
project(particles VERSION 0.1.0 LANGUAGES C CXX)

set(SRC_DIR src)
set(APP_DIR ${SRC_DIR}/app)
set(CORE_DIR ${SRC_DIR}/core)
set(LIB_DIR ${SRC_DIR}/lib)

add_executable(particles 
    ${APP_DIR}/main.cpp 
    ${LIB_DIR}/volk/volk.c
)
