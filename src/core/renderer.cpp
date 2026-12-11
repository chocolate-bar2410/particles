#include "renderer.hpp"

constexpr uint32_t WIDTH = 800;
constexpr uint32_t HEIGHT = 600;

const std::vector<char const*> validationLayers = {
    "VK_LAYER_KHRONOS_validation"
};

#ifdef NDEBUG
constexpr bool enableValidationLayers = false;
#else
constexpr bool enableValidationLayers = true;
#endif

std::vector<char const*> setupLayers(vk::raii::Context &vulkanContext,bool *success){
    std::vector<char const*> requiredLayers;
    if (enableValidationLayers) {
        requiredLayers.assign(validationLayers.begin(),validationLayers.end());
    }

    auto layerProperties = vulkanContext.enumerateInstanceLayerProperties();
    auto unsupportedLayerIterator = std::ranges::find_if(requiredLayers,
        [&layerProperties](auto const &requiredLayer) {
            return std::ranges::none_of(layerProperties,
            [requiredLayer](auto const &layerProperty) {
                return strcmp(layerProperty.layerName, requiredLayer) == 0; 
            });
        });

    if (unsupportedLayerIterator != requiredLayers.end()) {
        std::cerr << "Required layer not supported: " + std::string(*unsupportedLayerIterator);
        *success = false;
    } else {
        *success = true;
    }

    return requiredLayers;
}

std::vector<char const*> setupExtensions(vk::raii::Context &vulkanContext,bool *success){
    uint32_t glfwExtensionCount = 0;
    auto glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

    std::vector requiredExtensions(glfwExtensions, glfwExtensions + glfwExtensionCount);
    if (enableValidationLayers) {
        requiredExtensions.push_back(vk::EXTDebugUtilsExtensionName);
    }

    auto extensionProperties = vulkanContext.enumerateInstanceExtensionProperties();
    	auto unsupportedPropertyIt = std::ranges::find_if(requiredExtensions,
            [&extensionProperties](auto const &requiredExtension) {
                return std::ranges::none_of(extensionProperties,
                [requiredExtension](auto const &extensionProperty) { 
                    return strcmp(extensionProperty.extensionName, requiredExtension) == 0; 
                });
            });

		if (unsupportedPropertyIt != requiredExtensions.end()) {
            std::cerr << "Required extension not supported: " + std::string(*unsupportedPropertyIt);
            *success = false;
        } else {
            *success = true;
        }

    return requiredExtensions;
}

bool Renderer::init(){

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE,GLFW_FALSE);

    window = glfwCreateWindow(WIDTH,HEIGHT,"particle simulation",nullptr,nullptr);

    constexpr vk::ApplicationInfo appInfo {
        .pApplicationName = "particles",
        .applicationVersion = VK_MAKE_VERSION(0,1,0),
        .pEngineName = "particles",
        .engineVersion = VK_MAKE_VERSION(0,1,0),
        .apiVersion = vk::ApiVersion14
    };

    bool layersSuccessful;
    std::vector<char const*> requiredLayers = setupLayers(vulkanContext,&layersSuccessful);

    if (layersSuccessful == false) return false;

    bool extensionsSuccessful;
    std::vector<char const*> requiredExtensions = setupExtensions(vulkanContext,&extensionsSuccessful);

    if (extensionsSuccessful == false) return false;


    vk::InstanceCreateInfo createInfo {
        .pApplicationInfo = &appInfo,
        .enabledLayerCount = static_cast<uint32_t>(requiredLayers.size()),
        .ppEnabledLayerNames = requiredLayers.data(),
        .enabledExtensionCount = static_cast<uint32_t>(requiredExtensions.size()),
        .ppEnabledExtensionNames = requiredExtensions.data(),
    };

    vulkanInstance = vk::raii::Instance(vulkanContext,createInfo);

    std::cout << "Renderer initalised\n";

    return true;
}

VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(
    vk::DebugUtilsMessageSeverityFlagBitsEXT severity, 
    vk::DebugUtilsMessageTypeFlagsEXT type, 
    const vk::DebugUtilsMessengerCallbackDataEXT *pCallbackData, 
    void *
){
    if (severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eError || severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning)
    {
        std::cerr << "validation layer: type " << to_string(type) << " msg: " << pCallbackData->pMessage << std::endl;
    }

    return vk::False;
}

void Renderer::setupDebugMessager(){
    if (!enableValidationLayers) return;
    vk::DebugUtilsMessageSeverityFlagsEXT severityFlags(vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning | vk::DebugUtilsMessageSeverityFlagBitsEXT::eError);

    vk::DebugUtilsMessageTypeFlagsEXT messageTypeFlags(
        vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral |
        vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance |
        vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation
    );

    vk::DebugUtilsMessengerCreateInfoEXT messengerCreateInfo{
        .messageSeverity = severityFlags,
        .messageType = messageTypeFlags,
        .pfnUserCallback = &debugCallback
    };

    debugMessenger = vulkanInstance.createDebugUtilsMessengerEXT(messengerCreateInfo);
}

void Renderer::run(){
    std::cout << "Renderer running\n";

    while(!glfwWindowShouldClose(window)){
        glfwPollEvents();
    }

}

void Renderer::cleanup(){
    std::cout << "Renderer finished\n";
}

