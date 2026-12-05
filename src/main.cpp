#include "Foundation/NSString.hpp"
#include "Metal/MTL4CommandAllocator.hpp"
#include "Metal/MTL4CommandQueue.hpp"

#include "SDL3/SDL_events.h"
#include "SDL3/SDL_oldnames.h"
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
#include <stdexcept>
#include <vector>

#include <vulkan/vulkan.h>

// enable the validation layer on debug builds

#ifdef NDEBUG
const bool enableValidationLayers = false;
#else
const bool enableValidationLayers = true;
#endif

// debug messenger for validation layer
VkResult CreateDebugUtilsMessengerEXT(
    VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT *pCreateInfo,
    const VkAllocationCallbacks *pAllocator,
    VkDebugUtilsMessengerEXT *pDebugMessenger) {
  // get the function pointer for vkCreateDebugUtilsMessengerEXT which will be
  // simmilar to the vkCreateInstance function pointer. This is because the
  // debug messenger is an extension and not part of the core Vulkan API.
  auto func = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
      instance, "vkCreateDebugUtilsMessengerEXT");
  if (func != nullptr) {
    return func(instance, pCreateInfo, pAllocator, pDebugMessenger);
  } else {
    return VK_ERROR_EXTENSION_NOT_PRESENT;
  }
}

void DestroyDebugUtilsMessengerEXT(VkInstance instance,
                                   VkDebugUtilsMessengerEXT debugMessenger,
                                   const VkAllocationCallbacks *pAllocator) {
  auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
      instance, "vkDestroyDebugUtilsMessengerEXT");
  if (func != nullptr) {
    func(instance, debugMessenger, pAllocator);
  }
}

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
  // validation layer vector
  const std::vector<const char *> validationLayers = {
      "VK_LAYER_KHRONOS_validation"};
  // debug messenger for validation layer
  VkDebugUtilsMessengerEXT debugMessenger;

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
    setupDebugMessenger();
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
      // Destroy debug messenger if validation layers are enabled
      if (enableValidationLayers) {
        DestroyDebugUtilsMessengerEXT(instance, debugMessenger, nullptr);
      }
      // Destroy Vulkan instance
      vkDestroyInstance(instance, nullptr);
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
#ifdef __APPLE__
    createInfo.enabledLayerCount |=
        VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
#endif
    // attach the validation layers if enabled as it is optional and not
    // required for the application to run

    // create the debug info for the validation layer if enabled
    VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo;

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

    printAvailableExtensions();
  }

  // function to get the required extensions for Vulkan from SDL
  std::vector<const char *> getRequiredExtensions() {
    std::vector<const char *> extensionsVector;
    // get the number of extensions required by SDL
    unsigned int sdlExtensionCount = 0;
    Uint32 extensionCount = 0;
    const char *const *extensions =
        SDL_Vulkan_GetInstanceExtensions(&extensionCount);
    if (!extensions) {
      throw std::runtime_error("Failed to get Vulkan extensions from SDL");
    }
    extensionsVector.push_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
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
  static VKAPI_ATTR VkBool32 VKAPI_CALL
  debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
                VkDebugUtilsMessageTypeFlagsEXT messageType,
                const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData,
                void *pUserData) {
    std::cerr << "validation layer: " << pCallbackData->pMessage << std::endl;
    return VK_FALSE;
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
