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

std::vector<const char*> requiredDeviceExtension = {vk::KHRSwapchainExtensionName};

bool isDeviceSuitable(vk::raii::PhysicalDevice const & physicalDevice){
    // Check if the physicalDevice supports the Vulkan 1.3 API version
    bool supportsVulkan1_3 = physicalDevice.getProperties().apiVersion >= vk::ApiVersion13;

    // Check if any of the queue families support graphics operations
    auto queueFamilies = physicalDevice.getQueueFamilyProperties();
    bool supportsGraphics = std::ranges::any_of(queueFamilies, [](auto const & qfp) { 
        return !!(qfp.queueFlags & vk::QueueFlagBits::eGraphics); 
    });

    // Check if all required physicalDevice extensions are available
    auto availableDeviceExtensions = physicalDevice.enumerateDeviceExtensionProperties();
    bool supportsAllRequiredExtensions =
    std::ranges::all_of(requiredDeviceExtension, 
        [&availableDeviceExtensions](auto const & requiredDeviceExtension) {
        return std::ranges::any_of(availableDeviceExtensions,
            [requiredDeviceExtension](auto const & availableDeviceExtension){ 
                return strcmp(availableDeviceExtension.extensionName, requiredDeviceExtension) == 0;
            });
        });

    // Check if the physicalDevice supports the required features (shader draw parameters, dynamic rendering and extended dynamic state)
    auto features = physicalDevice.template getFeatures2<
    vk::PhysicalDeviceFeatures2,
    vk::PhysicalDeviceVulkan11Features,
    vk::PhysicalDeviceVulkan13Features,
    vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>();

    bool supportsRequiredFeatures = features.template get<vk::PhysicalDeviceVulkan11Features>().shaderDrawParameters 
                                && features.template get<vk::PhysicalDeviceVulkan13Features>().dynamicRendering 
                                && features.template get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>().extendedDynamicState;

    // Return true if the physicalDevice meets all the criteria
  return supportsVulkan1_3 && supportsGraphics && supportsAllRequiredExtensions && supportsRequiredFeatures;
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

    // setup extensions and validation layers
    
    bool layersSuccessful;
    std::vector<char const*> requiredLayers = setupLayers(vulkanContext,&layersSuccessful);

    if (layersSuccessful == false) return false;

    bool extensionsSuccessful;
    std::vector<char const*> requiredExtensions = setupExtensions(vulkanContext,&extensionsSuccessful);

    if (extensionsSuccessful == false) return false;

    // setup instance

    vk::InstanceCreateInfo createInfo {
        .pApplicationInfo = &appInfo,
        .enabledLayerCount = static_cast<uint32_t>(requiredLayers.size()),
        .ppEnabledLayerNames = requiredLayers.data(),
        .enabledExtensionCount = static_cast<uint32_t>(requiredExtensions.size()),
        .ppEnabledExtensionNames = requiredExtensions.data(),
    };

    vulkanInstance = vk::raii::Instance(vulkanContext,createInfo);
    setupDebugMessager();
    // setup surface

    VkSurfaceKHR _surface;
    if (glfwCreateWindowSurface(*vulkanInstance,window,nullptr,&_surface) != 0){
        std::cerr << "failed to create window surface.\n";
        return false;
    }

    windowSurface = vk::raii::SurfaceKHR(vulkanInstance,_surface);

    // setup devices
    if (!setupDevices()){
        std::cerr << "failed to setup devices\n";
        return false;
    };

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

bool Renderer::setupDevices(){
    auto physicalDevices = vulkanInstance.enumeratePhysicalDevices();
    if (physicalDevices.empty()) {
        std::cerr << "Failed to find GPUs with vulkan support\n";
        return false;
    }

    auto const deviceIterator = std::ranges::find_if(physicalDevices, [&](auto const & physicalDevice) { 
        return isDeviceSuitable(physicalDevice); 
    });

    if(deviceIterator == physicalDevices.end()) {
        std::cerr << "Failed to find a suitable GPU\n";
        return false;
    }

    physicalDevice = *deviceIterator;

    std::vector<vk::QueueFamilyProperties> queueFamilyProperties = physicalDevice.getQueueFamilyProperties();
    auto graphicsQueueFamilyProperty = std::ranges::find_if(queueFamilyProperties, [](auto const &qfp) { 
        return (qfp.queueFlags & vk::QueueFlagBits::eGraphics) != static_cast<vk::QueueFlags>(0); 
    });

    uint32_t queueIndex = ~0;
    for(uint32_t qfpindex = 0; qfpindex < queueFamilyProperties.size(); qfpindex++){
        if ((queueFamilyProperties[qfpindex].queueFlags & vk::QueueFlagBits::eGraphics) && physicalDevice.getSurfaceSupportKHR(qfpindex,*windowSurface)){
            queueIndex = qfpindex;
            break;
        }
    }

    if(queueIndex == ~0){
        std::cerr << "Could not find a queue for graphics and presentation.";
        return false;
    }

    float queuePriority = 0.0f;
    vk::DeviceQueueCreateInfo queueCreateInfo {
        .queueFamilyIndex = queueIndex,
        .queueCount = 1,
        .pQueuePriorities = &queuePriority
    };

    vk::StructureChain<
    vk::PhysicalDeviceFeatures2,
    vk::PhysicalDeviceVulkan11Features,
    vk::PhysicalDeviceVulkan13Features,
    vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT
    > featureChain = {
        {},
        {.shaderDrawParameters = true},
        {.dynamicRendering = true},
        {.extendedDynamicState = true}
    };

    std::vector<const char*> requiredDeviceExtensions = {
        vk::KHRSwapchainExtensionName
    };

    vk::DeviceCreateInfo deviceCreateInfo {
        .pNext = &featureChain.get<vk::PhysicalDeviceFeatures2>(),
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &queueCreateInfo,
        .enabledExtensionCount = static_cast<uint32_t>(requiredDeviceExtension.size()),
        .ppEnabledExtensionNames = requiredDeviceExtensions.data()
    };

    logicalDevice = vk::raii::Device(physicalDevice,deviceCreateInfo);
    graphicsQueue = vk::raii::Queue(logicalDevice,queueIndex, 0);

    return true;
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

