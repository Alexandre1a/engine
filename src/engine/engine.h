#pragma once
// Normal header

#include "types.h"

class Engine {
  public:
    bool        _isInitialized  { false };
    int         _frameNumber    { 0 };
    VkExtent2D  _windowExtent   { 1700, 900 };

    GLFWwindow  *window         { nullptr };

    void init();

    void cleanup();

    void draw();

    void run();
};

#ifdef ENGINE_IMPL
// Implementation

#include "initializers.h"
#define CALLBACK_IMPL
#include "callbacks.h"

void Engine::init() {
  #ifndef NDEBUG
  fmt::println("Initializing the engine...");
  #endif

  glfwInit();

  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

  window = glfwCreateWindow(
    static_cast<uint32_t>(_windowExtent.width),
    static_cast<uint32_t>(_windowExtent.height),
    "Engine",
    nullptr,
    nullptr
  );

  glfwSetKeyCallback(window, Callback::keyboardCallback);

  _isInitialized = true;

  #ifndef NDEBUG
  fmt::println("Engine Initialized !");
  #endif
}

void Engine::cleanup() {
  if (_isInitialized) {
    glfwDestroyWindow(window);
    glfwTerminate();
  }
}

void Engine::draw() {
  // Todo
}

void Engine::run() {
  bool stopRendering = false;

  while (!glfwWindowShouldClose(window)) {
    glfwPollEvents();

    if (glfwGetWindowAttrib(window, GLFW_ICONIFIED)) {
      stopRendering = true;
    } else {
      stopRendering = false;
    }

    if (stopRendering) {
      // Minimized, pause
      std::this_thread::sleep_for(std::chrono::milliseconds(100));
      continue;
    }

    draw();

  }
}

#endif
