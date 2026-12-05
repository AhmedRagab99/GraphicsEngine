#include "Foundation/NSString.hpp"
#include "Metal/MTL4CommandAllocator.hpp"
#include "Metal/MTL4CommandQueue.hpp"

#include "SDL3/SDL_events.h"
#include "SDL3/SDL_oldnames.h"
#include "SDL3/SDL_stdinc.h"
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"

#include <Foundation/Foundation.hpp>
#include <GLFW/glfw3.h>
#include <Metal/Metal.hpp>
#include <QuartzCore/QuartzCore.hpp>
#include <SDL3/SDL.h>
#include <SDL3/SDL_metal.h>
#include <SDL3/SDL_vulkan.h>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <optional>
#include <set>
#include <stdexcept>
#include <vector>

#include <vulkan/vulkan.h>

// enable the validation layer on debug builds

#ifdef NDEBUG
const bool enableValidationLayers = false;
#else
const bool enableValidationLayers = true;
#endif

const std::vector<const char *> deviceExtensions = {};
// validation layer vector
const std::vector<const char *> validationLayers = {
    "VK_LAYER_KHRONOS_validation"};
// struct to hold the queue family indices for the physical device
struct QueueFamilyIndices {
  std::optional<uint32_t> graphicsFamily;
  std::optional<uint32_t> presentFamily;

  bool isComplete() {
    return graphicsFamily.has_value() && presentFamily.has_value();
  }
};

class HelloTriangleApplication {

public:
  void run() {
    initWindow();
    initVulkan();
    mainLoop();
    terminateApplication();
  }

private:
  SDL_Window *window;
  const uint32_t WIDTH = 800;
  const uint32_t HEIGHT = 600;

  // vulkan instance, device, swapchain, etc. would be declared here
  VkInstance instance;

  // debug messenger for validation layer
  VkDebugUtilsMessengerEXT debugMessenger;
  VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo;

  // physycal device, logical device
  VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;

  VkDevice device;
  VkQueue graphicsQueue;
  VkQueue presentQueue;
  VkSurfaceKHR surface;

  void initWindow() {
    // Initialize only the video subsystem
    if (!SDL_Init(SDL_INIT_VIDEO)) {
      std::cerr << "Failed to initialize SDL: " << SDL_GetError() << std::endl;
      throw std::runtime_error("SDL initialization failed");
    }

    // SDL_WINDOW_VULKAN acts like GLFW_NO_API, prepping it for Vulkan
    // We omit SDL_WINDOW_RESIZABLE to keep it a fixed size
    SDL_WindowFlags flags = SDL_WINDOW_VULKAN;

    window = SDL_CreateWindow("my first triangle using vulkan", WIDTH, HEIGHT,
                              flags);
    if (!window) {
      std::cerr << "Failed to create SDL window: " << SDL_GetError()
                << std::endl;
      SDL_Quit();
      throw std::runtime_error("SDL Window creation failed");
    }
  }

  void initVulkan() {
    // create Vulkan instance
    createInstance();
    if (enableValidationLayers) {
      setupDebugMessenger();
    }
    createSurface();
    pickPhysicalDevice();
    createLogicalDevice();
  }

  void createSurface() {
    // create a Vulkan surface for the SDL window
    // create allocator for the surface
    if (!SDL_Vulkan_CreateSurface(window, instance, nullptr, &surface)) {
      throw std::runtime_error(
          std::string("failed to create window surface! ") + SDL_GetError());
    }
  }

  void mainLoop() {
    bool running = true;
    SDL_Event event;
    while (running) {
      while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_EVENT_QUIT:
          running = false;
          break;
        default:
          break;
        }
      }
    }
  }

  void terminateApplication() {
    if (window) {
      vkDestroyDevice(device, nullptr);
      // Destroy debug messenger if validation layers are enabled
      if (enableValidationLayers) {
        // destroy the debug messenger using the function pointer
        destroyDebugUtilsMessengerEXT(instance, debugMessenger, nullptr);
      }
      vkDestroySurfaceKHR(instance, surface, nullptr);
      vkDestroyInstance(instance, nullptr);
      // Destroy Vulkan instance
      SDL_DestroyWindow(window);

      window = nullptr;
    }

    SDL_Quit();
  }

  // Vulkan instance creation
  void createInstance() {

    // check for the validation layer support if enabled
    if (enableValidationLayers && !checkValidationLayerSupport()) {
      throw std::runtime_error(
          "validation layers requested, but not available!");
    }
    // create Vulkan instance
    VkApplicationInfo appInfo = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName = "Hello Triangle",
        .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
        .pEngineName = "No Engine",
        .engineVersion = VK_MAKE_VERSION(1, 0, 0),
        .apiVersion = VK_API_VERSION_1_2, // needed to query the driver name
    };

    // create vulkan info
    VkInstanceCreateInfo createInfo = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = &appInfo,
    };

    // attach the application info and create the extensions list
    auto extensions = getRequiredExtensions();
    createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    createInfo.ppEnabledExtensionNames = extensions.data();
    // for mac os
    createInfo.flags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
    // attach the validation layers if enabled as it is optional and not
    // required for the application to run

    // create the debug info for the validation layer if enabled

    // attach the validation layers if enabled as it is optional and not
    // required for the application to run
    if (enableValidationLayers) {
      createInfo.enabledLayerCount =
          static_cast<uint32_t>(validationLayers.size());
      createInfo.ppEnabledLayerNames = validationLayers.data();
      populateDebugMessengerCreateInfo(debugCreateInfo);
      // watches the instance creation and destruction and reports any issues to
      // the debug callback
      createInfo.pNext = (VkDebugUtilsMessengerCreateInfoEXT *)&debugCreateInfo;
    } else {
      createInfo.enabledLayerCount = 0;
      createInfo.pNext = nullptr;
    }
    if (vkCreateInstance(&createInfo, nullptr, &instance) != VK_SUCCESS) {
      throw std::runtime_error("failed to create instance!");
    }

    // printAvailableExtensions();
  }

  // function to get the required extensions for Vulkan from SDL
  std::vector<const char *> getRequiredExtensions() {
    // get the number of extensions required by SDL
    Uint32 extensionCount = 0;
    const char *const *extensions =
        SDL_Vulkan_GetInstanceExtensions(&extensionCount);
    if (!extensions) {
      throw std::runtime_error("Failed to get Vulkan extensions from SDL");
    }
    // surface extensions: without them SDL_Vulkan_CreateSurface fails
    std::vector<const char *> extensionsVector(extensions,
                                               extensions + extensionCount);
#ifdef __APPLE__
    extensionsVector.push_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
    extensionsVector.push_back(
        VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME);
#endif

    // add the extensions to the vector inspectoin report
    if (enableValidationLayers) {
      extensionsVector.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    }
    return extensionsVector;
  }

  // pop the required extensions for Vulkan from SDL

  void populateDebugMessengerCreateInfo(
      VkDebugUtilsMessengerCreateInfoEXT &createInfo) {
    createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    createInfo.messageSeverity =
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    createInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                             VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                             VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    createInfo.pfnUserCallback = debugCallback;
  }

  void setupDebugMessenger() {
    if (!enableValidationLayers)
      return;

    VkDebugUtilsMessengerCreateInfoEXT createInfo;
    populateDebugMessengerCreateInfo(createInfo);

    if (CreateDebugUtilsMessengerEXT(instance, &createInfo, nullptr,
                                     &debugMessenger) != VK_SUCCESS) {
      throw std::runtime_error("failed to set up debug messenger!");
    }
  }

  // function to print the available Vulkan extensions
  void printAvailableExtensions() {
    uint32_t extensionCount = 0;
    vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, nullptr);

    std::vector<VkExtensionProperties> availableExtensions(extensionCount);
    vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount,
                                           availableExtensions.data());

    std::cout << "Available Vulkan extensions: " << extensionCount << "\n";
    for (const auto &extension : availableExtensions) {
      std::cout << "\t" << extension.extensionName << "\n";
    }
  }

  // used to check the validatoin layers are available
  bool checkValidationLayerSupport() {
    uint32_t layerCount;
    vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
    std::vector<VkLayerProperties> availableLayers(layerCount);
    vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());
    for (const char *layerName : validationLayers) {
      bool layerFound = false;
      for (const auto &layerProperties : availableLayers) {
        if (strcmp(layerName, layerProperties.layerName) == 0) {
          layerFound = true;
          break;
        }
      }
      if (!layerFound) {
        return false;
      }
    }
    return true;
  }

  VkResult CreateDebugUtilsMessengerEXT(
      VkInstance instance,
      const VkDebugUtilsMessengerCreateInfoEXT *pCreateInfo,
      const VkAllocationCallbacks *pAllocator,
      VkDebugUtilsMessengerEXT *pDebugMessenger) {
    auto func = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
        instance, "vkCreateDebugUtilsMessengerEXT");
    if (func != nullptr) {
      return func(instance, pCreateInfo, pAllocator, pDebugMessenger);
    } else {
      return VK_ERROR_EXTENSION_NOT_PRESENT;
    }
  }

  void destroyDebugUtilsMessengerEXT(VkInstance instance,
                                     VkDebugUtilsMessengerEXT debugMessenger,
                                     const VkAllocationCallbacks *pAllocator) {
    auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
        instance, "vkDestroyDebugUtilsMessengerEXT");
    if (func != nullptr) {
      func(instance, debugMessenger, pAllocator);
    }
  }

  // debug callback function for validation layer
  static VKAPI_ATTR VkBool32 VKAPI_CALL
  debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
                VkDebugUtilsMessageTypeFlagsEXT messageType,
                const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData,
                void *pUserData) {
    std::cerr << "validation layer: " << pCallbackData->pMessage << std::endl;
    return VK_FALSE;
  }
  void pickPhysicalDevice() {
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);
    if (deviceCount == 0) {
      throw std::runtime_error("failed to find GPUs with Vulkan support!");
    }
    // get the list of devices
    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());
    for (const auto &device : devices) {
      // shortcut: assumes every device supports Vulkan 1.2; check apiVersion if
      // targeting older GPUs
      VkPhysicalDeviceDriverProperties driverProperties = {
          .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES};
      VkPhysicalDeviceProperties2 properties = {
          .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
          .pNext = &driverProperties};
      vkGetPhysicalDeviceProperties2(device, &properties);
      std::cout << "GPU: " << properties.properties.deviceName << " and "
                << properties.properties.deviceType
                << ", driver: " << driverProperties.driverName << std::endl;
      printQueueFamilies(device);
    }

    for (const auto &device : devices) {
      if (isDeviceSuitable(device)) {
        physicalDevice = device;
        break;
      }
    }

    if (physicalDevice == VK_NULL_HANDLE) {
      throw std::runtime_error("failed to find a suitable GPU!");
    }
  }

  // create logical device and get the graphics queue
  void createLogicalDevice() {
    QueueFamilyIndices indices = findQueueFamilies(physicalDevice);
    // create the queue create info for the graphics queue
    std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
    // use a set to avoid duplicate queue families
    std::set<uint32_t> uniqueQueueFamilies = {indices.graphicsFamily.value(),
                                              indices.presentFamily.value()};
    float queuePriority = 1.0f;
    // create the queue create info for each unique queue family
    for (uint32_t queueFamily : uniqueQueueFamilies) {
      VkDeviceQueueCreateInfo queueCreateInfo = {
          .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
          .queueFamilyIndex = queueFamily,
          .queueCount = 1,
          .pQueuePriorities = &queuePriority, // Highest

      };
      queueCreateInfos.push_back(queueCreateInfo);
    }

    uint32_t count = 0;
    vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &count,
                                         nullptr);
    std::vector<VkExtensionProperties> available(count);
    vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &count,
                                         available.data());

    std::vector<const char *> enabledExtensions = deviceExtensions;
    for (const auto &e : available)
      if (strcmp(e.extensionName, "VK_KHR_portability_subset") == 0)
        enabledExtensions.push_back("VK_KHR_portability_subset");

    VkPhysicalDeviceFeatures deviceFeatures = {};

    VkDeviceCreateInfo createInfo = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size()),
        .pQueueCreateInfos = queueCreateInfos.data(),
        .enabledExtensionCount =
            static_cast<uint32_t>(enabledExtensions.size()),
        .ppEnabledExtensionNames = enabledExtensions.data(),
        .pEnabledFeatures = &deviceFeatures,

    };

    if (vkCreateDevice(physicalDevice, &createInfo, nullptr, &device) !=
        VK_SUCCESS) {
      // print the errror message to the console
      throw std::runtime_error("failed to create logical device! ");
    }
    vkGetDeviceQueue(device, indices.graphicsFamily.value(), 0, &graphicsQueue);
    vkGetDeviceQueue(device, indices.presentFamily.value(), 0, &presentQueue);
    std::cout << "graphics queue: " << graphicsQueue
              << " present queue: " << presentQueue << std::endl;
  }

  bool isDeviceSuitable(VkPhysicalDevice device) {
    // find the queue families for the device
    QueueFamilyIndices indices = findQueueFamilies(device);
    return indices.isComplete(); // For now, we consider all devices suitable.
                                 // You can add more checks here.
  }

  void printQueueFamilies(VkPhysicalDevice device) {

    uint32_t queueFamilyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount,
                                             nullptr);
    std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount,
                                             queueFamilies.data());
    for (uint32_t i = 0; i < queueFamilies.size(); i++) {
      VkFlags queueFlags = queueFamilies[i].queueFlags;
      std::cout << "Queue Family " << i << ": "
                << ((queueFlags & VK_QUEUE_GRAPHICS_BIT) ? "Graphics " : "")
                << ((queueFlags & VK_QUEUE_COMPUTE_BIT) ? "Compute " : "")
                << ((queueFlags & VK_QUEUE_TRANSFER_BIT) ? "Transfer " : "")
                << ((queueFlags & VK_QUEUE_SPARSE_BINDING_BIT)
                        ? "Sparse Binding "
                        : "")
                << std::endl;
    }
  }

  QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device) {
    QueueFamilyIndices indices;

    uint32_t queueFamilyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount,
                                             nullptr);

    std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount,
                                             queueFamilies.data());

    int i = 0;
    for (const auto &queueFamily : queueFamilies) {
      if (queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT) {
        indices.graphicsFamily = i;
      }
      VkBool32 presentSupport = false;
      vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &presentSupport);
      if (presentSupport) {
        indices.presentFamily = i;
      }
      if (indices.isComplete()) {
        break;
      }
      i++;
    }

    return indices;
  }
};

int main() {
  HelloTriangleApplication application;

  try {
    // running app
    application.run();
  } catch (const std::exception &error) {
    std::cerr << error.what() << std::endl;
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
