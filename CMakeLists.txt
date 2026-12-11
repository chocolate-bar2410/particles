cmake_minimum_required(VERSION 3.10.0)
project(particles VERSION 0.1.0 LANGUAGES C CXX)

list(APPEND CMAKE_PREFIX_PATH "$ENV{VULKAN_SDK}")
find_package(Vulkan REQUIRED)

set(SRC_DIR src)
set(APP_DIR ${SRC_DIR}/app)
set(CORE_DIR ${SRC_DIR}/core)
set(LIB_DIR ${SRC_DIR}/lib)

add_executable(particles 
    ${APP_DIR}/main.cpp 
    ${APP_DIR}/application.cpp 

    ${CORE_DIR}/renderer.cpp 
    
    ${LIB_DIR}/volk/volk.c
)

target_include_directories(particles PUBLIC 
    ${SRC_DIR}
    $ENV{VULKAN_SDK}/Include
)

include(FetchContent)
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4
    GIT_SHALLOW    TRUE
)

FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_SHALLOW    TRUE
)

FetchContent_Declare(
    vma
    GIT_REPOSITORY https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git
    GIT_TAG        v3.4.0
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(glfw glm vma)

target_link_libraries(particles PUBLIC glfw glm gdi32 GPUOpen::VulkanMemoryAllocator)
target_link_libraries(particles PRIVATE 
    Vulkan::Vulkan 
)