#include "Foundation/NSString.hpp"
#include "Metal/MTL4CommandAllocator.hpp"
#include "Metal/MTL4CommandQueue.hpp"

#include "SDL3/SDL_events.h"
#include "SDL3/SDL_oldnames.h"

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

  void initVulkan() {}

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
      SDL_DestroyWindow(window);
      window = nullptr;
    }
    SDL_Quit();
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
