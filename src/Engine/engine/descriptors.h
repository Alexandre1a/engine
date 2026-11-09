#ifndef DESCRIPTORS_H
#define DESCRIPTORS_H
// Header
// Other includes
#include "Common/Types.h"
#include <cstdint>
#include <fmt/base.h>
#include <span>
#include <vulkan/vulkan_core.h>


struct DescriptorLayoutBuilder {
  std::vector<VkDescriptorSetLayoutBinding> bindings;

  void addBinding(
    uint32_t binding,
    VkDescriptorType type
  );

  void clear();

  VkDescriptorSetLayout build (
    VkDevice device,
    VkShaderStageFlags shaderStages,
    void* pNext = nullptr,
    VkDescriptorSetLayoutCreateFlags flags = 0
  );
};

struct DescriptorAllocatorGrowable {
  public:
    struct PoolSizeRatio {
      VkDescriptorType type;
      float ratio;
    };

    void init(
      VkDevice device,
      uint32_t initialSets,
      std::span<PoolSizeRatio> poolRatios
    );

    void clearPools(VkDevice device);

    void destroyPools(VkDevice device);

    VkDescriptorSet allocate(
      VkDevice device,
      VkDescriptorSetLayout layout,
      void* pNext = nullptr
    );
  private:
    VkDescriptorPool getPool(VkDevice device);
    VkDescriptorPool createPool(
      VkDevice device,
      uint32_t setCount,
      std::span<PoolSizeRatio> poolRatios
    );

    std::vector<PoolSizeRatio> ratios;
    std::vector<VkDescriptorPool> fullPools;
    std::vector<VkDescriptorPool> readyPools;
    uint32_t setsPerPool;
};

struct DescriptorAllocator {
  struct PoolSizeRatio {
    VkDescriptorType type;
    float            ratio;
  };

  VkDescriptorPool pool;

  void initPool(
    VkDevice device,
    uint32_t maxSets,
    std::span<PoolSizeRatio> poolRatios
  );

  void clearDescriptors(
    VkDevice device
  );

  void destroyPool(
    VkDevice device
  );

  VkDescriptorSet allocate(
    VkDevice device,
    VkDescriptorSetLayout layout
  );

};

#endif

#ifdef DESCRIPTORS_IMPL
#ifndef DESCRIPTORS_IMPL_H
#define DESCRIPTORS_IMPL_H
// The actual implementation

void DescriptorLayoutBuilder::addBinding(
  uint32_t binding,
  VkDescriptorType type
){
  #ifdef DEBUG
  fmt::println("[DescriptorLayoutBuilder] Adding a descriptor set binding...");
  #endif
  VkDescriptorSetLayoutBinding newBind {
    .binding          = binding,
    .descriptorType   = type,
    .descriptorCount  = 1
  };

  bindings.push_back(newBind);
  #ifdef DEBUG
  fmt::println("[DescriptorLayoutBuilder] Descriptor set binding added !");
  #endif
}

void DescriptorLayoutBuilder::clear() {
  #ifdef DEBUG
  fmt::println("[DescriptorLayoutBuilder] Clearing a descriptor set...");
  #endif

  bindings.clear();

  #ifdef DEBUG
  fmt::println("[DescriptorLayoutBuilder] Descriptor set cleared !");
  #endif
}

VkDescriptorSetLayout DescriptorLayoutBuilder::build (
  VkDevice device,
  VkShaderStageFlags shaderStages,
  void* pNext,
  VkDescriptorSetLayoutCreateFlags flags
) {
  #ifdef DEBUG
  fmt::println("[DescriptorLayoutBuilder] Building a descriptor set...");
  #endif

  for (auto& b : bindings) {
    b.stageFlags |= shaderStages;
  }

  VkDescriptorSetLayoutCreateInfo info = {
    .sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
    .pNext        = pNext,

    .flags        = flags,
    .bindingCount = (uint32_t)bindings.size(),
    .pBindings    = bindings.data(),
  };

  VkDescriptorSetLayout set;

  VK_CHECK(
    vkCreateDescriptorSetLayout(
      device,
      &info,
      nullptr,
      &set
    )
  );
  #ifdef DEBUG
  fmt::println("[DescriptorLayoutBuilder] Descriptor set built !");
  #endif
  return  set;
}

void DescriptorAllocator::initPool(
  VkDevice device,
  uint32_t maxSets,
  std::span<PoolSizeRatio> poolRatios
) {
  #ifdef DEBUG
  fmt::println("[DescriptorAllocator] Initializing a new pool..");
  #endif
  std::vector<VkDescriptorPoolSize> poolSizes;

  for (PoolSizeRatio ratio :  poolRatios) {
    poolSizes.push_back(VkDescriptorPoolSize {
      .type            = ratio.type,
      .descriptorCount = uint32_t(ratio.ratio * maxSets)
    });
  }

  VkDescriptorPoolCreateInfo poolInfo = {
    .sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
    .flags         = 0,
    .maxSets       = maxSets,
    .poolSizeCount = (uint32_t)poolSizes.size(),
    .pPoolSizes    = poolSizes.data()
  };

  vkCreateDescriptorPool(
    device,
    &poolInfo,
    nullptr,
    &pool
  );
  #ifdef DEBUG
  fmt::println("[DescriptorAllocator] Descriptor pool initialized...");
  #endif
}

void DescriptorAllocator::clearDescriptors(
  VkDevice device
) {
  #ifdef DEBUG
  fmt::println("[DescriptorAllocator] Clearing a descriptor set...");
  #endif
  vkResetDescriptorPool(
    device,
    pool,
    0
  );
  #ifdef DEBUG
  fmt::println("[DescriptorAllocator] Descriptor set cleared !");
  #endif
}

void DescriptorAllocator::destroyPool(
  VkDevice device
) {
  #ifdef DEBUG
  fmt::println("[DescriptorAllocator] Destroying a descriptor pool...");
  #endif
  vkDestroyDescriptorPool(
    device,
    pool,
    nullptr
  );

  #ifdef DEBUG
  fmt::println("[DescriptorAllocator] Descriptor pool destroyed !");
  #endif
}

VkDescriptorSet DescriptorAllocator::allocate(
  VkDevice device,
  VkDescriptorSetLayout layout
){
  VkDescriptorSetAllocateInfo allocInfo = {
    .sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
    .pNext              = nullptr,
    .descriptorPool     = pool,
    .descriptorSetCount = 1,
    .pSetLayouts        = &layout
  };

  VkDescriptorSet ds;

  VK_CHECK(
    vkAllocateDescriptorSets(
      device,
      &allocInfo,
      &ds
    )
  );

  return ds;
}

VkDescriptorPool DescriptorAllocatorGrowable::getPool(
  VkDevice device
) {
  VkDescriptorPool newPool;
  if (readyPools.size() != 0) {
    newPool = readyPools.back();
    readyPools.pop_back();
  } else {

  }

  return newPool; // temporary but should be this
}


#endif
#endif
