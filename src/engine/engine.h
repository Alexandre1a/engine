#pragma once
// Normal header

#include "types.h"
#include <vulkan/vulkan_core.h>

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

class Engine {
  public:
    bool        _isInitialized  { false };
    int         _frameNumber    { 0 };
    VkExtent2D  _windowExtent   { 1700, 900 };

    struct SDL_Window* _window  { nullptr };

    void init();

    void cleanup();

    void draw();

    void run();
};

#ifdef ENGINE_IMPL
// Implementation
// Change this to use GLFW later

#include "initializers.h"

void Engine::init() {
  #ifndef NDEBUG
  fmt::println("Initializing the engine...")
  #endif

  glfwInit();

  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

  window = glfwCreateWindow(
    static_cast<uint32_t>(windowExtent.width),
    static_cast<uint32_t>(windowExtent.height),
    "Engine",
    nullptr,
    nullptr
  );

  _isInitialized = true;

  #ifndef NDEBUG
  fmt::println("Engine Initialized !")
  #endif
}

void Engine::cleanup() {
  if (_isInitialized) {
    SDL_DestroyWindow(_window);
  }
}

void Engine::draw() {
  // Todo
}

void Engine::run() {
  SDL_Event e;
  bool bQuit = false;

  while (!bQuit) {
    while ( SDL_PollEvent(&e) != 0 ) {
      if ( e.type == SDL_QUIT ) {
        bQuit = true;
      }

      if (!GLFW_VISIBLE) {
        // Window is not visible (minimized or somehting else), throttle render
      }

      draw();
    }
  }
}

#endif
