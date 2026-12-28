#ifndef TYPES_H
#define TYPES_H
// Normal header
#include <array>
#include <chrono>
#include <cstdint>
#include <deque>
#include <fmt/base.h>
#include <fmt/chrono.h>
#include <fmt/format.h>
#include <functional>
#include <memory>
#include <optional>
#include <sago/platform_folders.h>
#include <span>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include <vk_mem_alloc.h>
#include <volk.h>
#include <vulkan/vk_enum_string_helper.h>
#include <vulkan/vulkan_core.h>

// #define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#define GLM_ENABLE_EXPERIMENTAL
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#define GLM_FORCE_RADIANS
#include <glm/gtx/transform.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>

// Custom headers
// #include "callbacks.h"
#include "Engine/engine/descriptors.h"
#include "Engine/engine/pipelines.h"
#include "Logger.h"
#include "Timer.h"

class Engine; // Forward declaration

// Custom macro
#define VK_CHECK(x)                                                            \
  do {                                                                         \
    VkResult err = x;                                                          \
    if (err) {                                                                 \
      fmt::println("[Engine:Error] Vulkan error : {}", string_VkResult(err));  \
      abort();                                                                 \
    }                                                                          \
  } while (0)

// Enums
enum class RenderRez { FIT, R800x800, R720p, R1080p, R2k };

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
      for (auto it = deletors.rbegin(); it != deletors.rend(); it++) {
        (*it)();
      }
      deletors.clear();
    }
};

struct AllocatedImage {
    VkImage image;
    VkImageView imageView;
    VmaAllocation allocation;
    VkExtent3D imageExtent;
    VkFormat imageFormat;
};

struct AllocatedBuffer {
    VkBuffer buffer;
    VmaAllocation allocation;
    VmaAllocationInfo info;
    uint32_t size; // In bytes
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
    glm::mat4 worldMatrix;
    VkDeviceAddress vertexBuffer;
};

enum class MaterialPass : uint8_t { MainColor, Transparent, Other };

struct MaterialPipeline {
    VkPipeline pipeline;
    VkPipelineLayout layout;
};

struct MaterialInstance {
    MaterialPipeline* pipeline;
    VkDescriptorSet materialSet;
    MaterialPass passType;
};
struct GLTFMaterial {
    MaterialInstance data;
};

struct GeoSurface {
    uint32_t startIndex;
    uint32_t count;

    std::shared_ptr<GLTFMaterial> material;
};

struct MeshAsset {
    std::string name;

    std::vector<GeoSurface> surfaces;
    GPUMeshBuffers meshBuffers;
};

struct RenderObject {
    uint32_t indexCount;
    uint32_t firstIndex;
    VkBuffer indexBuffer;

    MaterialInstance* material;

    glm::mat4 transform;
    VkDeviceAddress vertexBufferAddress;
};

struct GLTFMetallic_Roughness {
    MaterialPipeline opaquePipeline;
    MaterialPipeline transparentPipeline;

    VkDescriptorSetLayout materialLayout;

    struct MaterialConstants {
        glm::vec4 colorFactors;
        glm::vec4 metalRoughFactors;
        // Padding, for uniform buffers
        glm::vec4 extra[14];
    };

    struct MaterialResources {
        AllocatedImage colorImage;
        VkSampler colorSampler;
        AllocatedImage metalRoughImage;
        VkSampler metalRoughSampler;
        VkBuffer dataBuffer;
        uint32_t dataBufferOffset;
    };

    DescriptorWriter writer;

    void buildPipelines(Engine* engine);

    void clearResources(VkDevice device);

    MaterialInstance writeMaterial(
      VkDevice device,
      MaterialPass pass,
      const MaterialResources& resources,
      DescriptorAllocatorGrowable& descriptorAllocator
    );
};

struct DrawContext {
    std::vector<RenderObject> OpaqueSurfaces;
};
// Base class for a renderable dynamic object
class IRenderable {
    // Df is a virtual thing
    virtual void Draw(
      const glm::mat4& topMatrix,
      DrawContext& ctx
    ) = 0;
};

// Implementation of a drawable scene node.
// the scene node can hold children and will also keep a transform to propagate
// to them
struct Node : public IRenderable {
    // parent pointer must be a weak pointer to avoid circular dependencies
    std::weak_ptr<Node> parent;
    std::vector<std::shared_ptr<Node>> children;

    glm::mat4 localTransform;
    glm::mat4 worldTransform;

    void refreshTransform(
      const glm::mat4& parentMatrix
    ) {
      worldTransform = parentMatrix * localTransform;
      for (auto c : children) {
        c->refreshTransform(worldTransform);
      }
    }

    virtual void Draw(
      const glm::mat4& topMatrix,
      DrawContext& ctx
    ) {
      // draw children
      for (auto& c : children) {
        c->Draw(topMatrix, ctx);
      }
    }
};

struct MeshNode : public Node {
    std::shared_ptr<MeshAsset> mesh;

    virtual void Draw(
      const glm::mat4& topMatrix,
      DrawContext& ctx
    ) override;
};

struct LoadedGLTF : public IRenderable {
    // Storage for all data from a given gltf file
    std::unordered_map<std::string, std::shared_ptr<MeshAsset>> meshes;
    std::vector<std::shared_ptr<MeshAsset>> allMeshes;
    std::unordered_map<std::string, std::shared_ptr<Node>> nodes;
    std::unordered_map<std::string, AllocatedImage> images;
    std::unordered_map<std::string, std::shared_ptr<GLTFMaterial>> materials;

    // Nodes that don't have a parent, for iterating through the file in tree
    // order
    std::vector<std::shared_ptr<Node>> topNodes;

    std::vector<VkSampler> samplers;

    DescriptorAllocatorGrowable descriptorPool;

    AllocatedBuffer materialDataBuffer;

    Engine* creator;

    ~LoadedGLTF() {
      clearAll();
    };

    virtual void Draw(
      const glm::mat4& topMatrix,
      DrawContext& ctx
    );

  private:
    void clearAll();
};

// Engine config
struct EngineConfig {
    int gpuIndex{-1};
    int32_t cubes{50};
    std::string modelPath;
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
