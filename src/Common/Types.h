#ifndef TYPES_H
#define TYPES_H
// Normal header
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <span>
#include <array>
#include <functional>
#include <deque>
#include <chrono>
#include <thread>
#include <fmt/base.h>
#include <fmt/format.h>
#include <fmt/chrono.h>
#include <stdexcept>
#include <cstdint>
#include <sago/platform_folders.h>

#include <volk.h>
#include <vulkan/vulkan_core.h>
#include <vulkan/vk_enum_string_helper.h>
#include <vk_mem_alloc.h>

//#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#define GLM_ENABLE_EXPERIMENTAL
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#define GLM_FORCE_RADIANS
#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>
#include <glm/gtx/transform.hpp>

// Custom headers
//#include "callbacks.h"
#include "Timer.h"
#include "Logger.h"

// Custom macro
#define VK_CHECK(x)                                        \
  do {                                                      \
    VkResult err = x;                                        \
    if (err) {                                                \
      fmt::println("[Engine:Error] Vulkan error : {}", string_VkResult(err)); \
      abort();                                                  \
    }                                                            \
  } while (0)                                                     \

// Enums
enum class RenderRez {
  FIT,
  R800x800,
  R720p,
  R1080p,
  R2k
};

// Custom types
struct DeletionQueue {
  std::deque<std::function<void()>> deletors;

  void pushFunction(
    std::function<void()>&& function
  ) {
    deletors.push_back(function);
  }

  void flush() {
    // Reverse iterate the deletion queue to destroy in order
    for (
      auto it = deletors.rbegin();
      it != deletors.rend();
      it++
      ) {
        (*it)();
      }
    deletors.clear();
  }
};

struct AllocatedImage {
  VkImage       image;
  VkImageView   imageView;
  VmaAllocation allocation;
  VkExtent3D    imageExtent;
  VkFormat      imageFormat;
};

struct AllocatedBuffer {
  VkBuffer          buffer;
  VmaAllocation     allocation;
  VmaAllocationInfo info;
  uint32_t          size; // In bytes
};

struct Vertex {
  alignas(16) glm::vec3 position;
  float uv_x;
  alignas(16) glm::vec3 normal;
  float uv_y;
  glm::vec4 color;
};

// Holds the ressouces required for a mesh
struct GPUMeshBuffers {
  AllocatedBuffer indexBuffer;
  AllocatedBuffer vertexBuffer;
  VkDeviceAddress vertexBufferAddress;
};

struct GPUDrawPushConstants {
  glm::mat4       worldMatrix;
  VkDeviceAddress vertexBuffer;
};

// Engine config
struct EngineConfig {
  int           gpuIndex {-1};
  std::string   modelPath;
};

// "Global" ? (I hope so) logger
// Logger logger;


#endif


#ifdef TYPES_IMPL
#ifndef TYPES_IMPL_H
#define TYPES_IMPL_H
// Implementation

#endif
#endif
