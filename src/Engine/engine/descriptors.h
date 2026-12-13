#ifndef DESCRIPTORS_H
#define DESCRIPTORS_H
// Header
// Other includes
#include "Common/Logger.h"
#include "Common/Types.h"
#include <cstdint>
#include <fmt/base.h>
#include <span>
#include <vulkan/vulkan_core.h>

// Tweak this value if required
#define MAX_SETS_PER_POOLS 4092

struct DescriptorLayoutBuilder {
    std::vector<VkDescriptorSetLayoutBinding> bindings;

    void addBinding(
      uint32_t binding,
      VkDescriptorType type
    );

    void clear();

    VkDescriptorSetLayout build(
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
        float ratio;
    };

    VkDescriptorPool pool;

    void initPool(
      VkDevice device,
      uint32_t maxSets,
      std::span<PoolSizeRatio> poolRatios
    );

    void clearDescriptors(VkDevice device);

    void destroyPool(VkDevice device);

    VkDescriptorSet allocate(
      VkDevice device,
      VkDescriptorSetLayout layout
    );
};

struct DescriptorWriter {
    // std::deque garantees the validity of the elments's pointers valid
    std::deque<VkDescriptorImageInfo> imageInfos;
    std::deque<VkDescriptorBufferInfo> bufferInfos;
    std::vector<VkWriteDescriptorSet> writes;

    void writeImage(
      int binding,
      VkImageView image,
      VkSampler sampler,
      VkImageLayout layout,
      VkDescriptorType type
    );

    void writeBuffer(
      int binding,
      VkBuffer buffer,
      size_t size,
      size_t offset,
      VkDescriptorType type
    );

    void clear();
    void updateSet(
      VkDevice device,
      VkDescriptorSet set
    );
};

#endif

#ifdef DESCRIPTORS_IMPL
#ifndef DESCRIPTORS_IMPL_H
  #define DESCRIPTORS_IMPL_H
// The actual implementation

// Descriptor layout builder

void DescriptorLayoutBuilder::addBinding(
  uint32_t binding,
  VkDescriptorType type
) {
  #ifdef DEBUG
  logger.logConsole(
    LogModule::DESCRIPTOR_LAYOUT,
    LogLevel::EINFO,
    "Adding a descriptor set binding..."
  );
  #endif
  VkDescriptorSetLayoutBinding newBind{
    .binding = binding, .descriptorType = type, .descriptorCount = 1
  };

  bindings.push_back(newBind);
  #ifdef DEBUG
  logger.logConsole(
    LogModule::DESCRIPTOR_LAYOUT,
    LogLevel::EINFO,
    "Descriptor set binding added !"
  );
  #endif
}

void DescriptorLayoutBuilder::clear() {
  #ifdef DEBUG
  logger.logConsole(
    LogModule::DESCRIPTOR_LAYOUT,
    LogLevel::EINFO,
    "Clearing a descriptor set..."
  );
  #endif

  bindings.clear();

  #ifdef DEBUG
  logger.logConsole(
    LogModule::DESCRIPTOR_LAYOUT, LogLevel::EINFO, "Descriptor set cleared !"
  );
  #endif
}

VkDescriptorSetLayout DescriptorLayoutBuilder::build(
  VkDevice device,
  VkShaderStageFlags shaderStages,
  void* pNext,
  VkDescriptorSetLayoutCreateFlags flags
) {
  #ifdef DEBUG
  logger.logConsole(
    LogModule::DESCRIPTOR_LAYOUT,
    LogLevel::EINIT,
    "Building a descriptor set..."
  );
  #endif

  for (auto& b : bindings) {
    b.stageFlags |= shaderStages;
  }

  VkDescriptorSetLayoutCreateInfo info = {
    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
    .pNext = pNext,

    .flags = flags,
    .bindingCount = (uint32_t)bindings.size(),
    .pBindings = bindings.data(),
  };

  VkDescriptorSetLayout set;

  VK_CHECK(vkCreateDescriptorSetLayout(device, &info, nullptr, &set));
  #ifdef DEBUG
  logger.logConsole(
    LogModule::DESCRIPTOR_LAYOUT, LogLevel::EINIT, "Descriptor set built !"
  );
  #endif
  return set;
}

// Descriptor allocator (classic)

void DescriptorAllocator::initPool(
  VkDevice device,
  uint32_t maxSets,
  std::span<PoolSizeRatio> poolRatios
) {
  #ifdef DEBUG
  logger.logConsole(
    LogModule::DESCRIPTOR_BUILDER, LogLevel::EINIT, "Initializing a new pool.."
  );
  #endif
  std::vector<VkDescriptorPoolSize> poolSizes;

  for (PoolSizeRatio ratio : poolRatios) {
    poolSizes.push_back(
      VkDescriptorPoolSize{
        .type = ratio.type, .descriptorCount = uint32_t(ratio.ratio * maxSets)
      }
    );
  }

  VkDescriptorPoolCreateInfo poolInfo = {
    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
    .flags = 0,
    .maxSets = maxSets,
    .poolSizeCount = (uint32_t)poolSizes.size(),
    .pPoolSizes = poolSizes.data()
  };

  vkCreateDescriptorPool(device, &poolInfo, nullptr, &pool);
  #ifdef DEBUG
  logger.logConsole(
    LogModule::DESCRIPTOR_BUILDER,
    LogLevel::EINIT,
    "Descriptor pool initialized !"
  );
  #endif
}

void DescriptorAllocator::clearDescriptors(
  VkDevice device
) {
  #ifdef DEBUG
  fmt::println("[DescriptorAllocator] Clearing a descriptor set...");
  #endif
  vkResetDescriptorPool(device, pool, 0);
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
  vkDestroyDescriptorPool(device, pool, nullptr);

  #ifdef DEBUG
  fmt::println("[DescriptorAllocator] Descriptor pool destroyed !");
  #endif
}

VkDescriptorSet DescriptorAllocator::allocate(
  VkDevice device,
  VkDescriptorSetLayout layout
) {
  VkDescriptorSetAllocateInfo allocInfo = {
    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
    .pNext = nullptr,
    .descriptorPool = pool,
    .descriptorSetCount = 1,
    .pSetLayouts = &layout
  };

  VkDescriptorSet ds;

  VK_CHECK(vkAllocateDescriptorSets(device, &allocInfo, &ds));

  return ds;
}

// Descriptor allocator (growable)

VkDescriptorPool DescriptorAllocatorGrowable::getPool(
  VkDevice device
) {
  VkDescriptorPool newPool;
  if (readyPools.size() != 0) {
    newPool = readyPools.back();
    readyPools.pop_back();
  } else {
  #ifdef DEBUG
    logger.logConsole(
      LogModule::DESCRIPTOR_ALLOCATOR,
      LogLevel::EINFO,
      "All pools full, creating another one !"
    ); // Aaah almost almost
  #endif
    // Yo aah need to create a new pool
    newPool = createPool(device, setsPerPool, ratios);

    setsPerPool = setsPerPool * 1.5; // Increases the sets per pools
    if (setsPerPool > MAX_SETS_PER_POOLS) {
      setsPerPool = MAX_SETS_PER_POOLS; // Caps the max sets
    }
  }
  return newPool;
}

VkDescriptorPool DescriptorAllocatorGrowable::createPool(
  VkDevice device,
  uint32_t setCount,
  std::span<PoolSizeRatio> poolRatios
) {
  #ifdef DEBUG
  logger.logConsole(
    LogModule::DESCRIPTOR_ALLOCATOR, LogLevel::EINFO, "Creating a new pool"
  );
  #endif
  std::vector<VkDescriptorPoolSize> poolSizes;
  for (PoolSizeRatio ratio : poolRatios) {
    poolSizes.push_back(
      VkDescriptorPoolSize{
        .type = ratio.type, .descriptorCount = uint32_t(ratio.ratio * setCount)
      }
    );
  }

  VkDescriptorPoolCreateInfo poolInfo = {
    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
    .flags = 0,
    .maxSets = setCount,
    .poolSizeCount = (uint32_t)poolSizes.size(),
    .pPoolSizes = poolSizes.data()
  };

  VkDescriptorPool newPool;
  vkCreateDescriptorPool(device, &poolInfo, nullptr, &newPool);
  // Never forget, return always last !
  return newPool;
}

void DescriptorAllocatorGrowable::init(
  VkDevice device,
  uint32_t initialSets,
  std::span<PoolSizeRatio> poolRatios
) {
  #ifdef DEBUG
  logger.logConsole(
    LogModule::DESCRIPTOR_ALLOCATOR,
    LogLevel::EINIT,
    "Initialising the allocator..."
  );
  #endif
  ratios.clear();

  for (auto r : poolRatios) {
    ratios.push_back(r);
  }
  VkDescriptorPool newPool = createPool(device, initialSets, poolRatios);

  setsPerPool = initialSets * 1.5; // Grows it for next allocation

  readyPools.push_back(newPool);

  #ifdef DEBUG
  logger.logConsole(
    LogModule::DESCRIPTOR_ALLOCATOR, LogLevel::EINIT, "Allocator initialised !"
  );
  #endif
}

void DescriptorAllocatorGrowable::clearPools(
  VkDevice device
) {
  for (auto p : readyPools) {
    vkResetDescriptorPool(device, p, 0);
  }
  for (auto p : fullPools) {
    vkResetDescriptorPool(device, p, 0);
    readyPools.push_back(p);
  }
  fullPools.clear();
}

void DescriptorAllocatorGrowable::destroyPools(
  VkDevice device
) {
  #ifdef DEBUG
  logger.logConsole(
    LogModule::DESCRIPTOR_ALLOCATOR,
    LogLevel::EINFO,
    "Destroying all (?) pools..."
  );
  #endif
  for (auto p : readyPools) {
    vkDestroyDescriptorPool(device, p, nullptr);
  }

  readyPools.clear();

  for (auto p : fullPools) {
    vkDestroyDescriptorPool(device, p, nullptr);
  }

  fullPools.clear();

  #ifdef DEBUG
  logger.logConsole(
    LogModule::DESCRIPTOR_ALLOCATOR, LogLevel::EINFO, "All pools destroyed !"
  );
  #endif
}

VkDescriptorSet DescriptorAllocatorGrowable::allocate(
  VkDevice device,
  VkDescriptorSetLayout layout,
  void* pNext
) {
  // Create or get the pool to use
  VkDescriptorPool poolToUse = getPool(device);

  VkDescriptorSetAllocateInfo allocInfo = {
    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
    .pNext = pNext,
    .descriptorPool = poolToUse,
    .descriptorSetCount = 1,
    .pSetLayouts = &layout
  };

  VkDescriptorSet ds; // ds is short for Descriptor Set
  VkResult result = vkAllocateDescriptorSets(device, &allocInfo, &ds);

  // Oops, failed
  if (
    result == VK_ERROR_OUT_OF_POOL_MEMORY || result == VK_ERROR_FRAGMENTED_POOL
  ) {
  #ifdef DEBUG
    logger.logConsole(
      LogModule::DESCRIPTOR_ALLOCATOR,
      LogLevel::EERROR,
      "Failed to allocate pool, retrying..."
    );
  #endif
    fullPools.push_back(poolToUse);

    poolToUse = getPool(device);

    allocInfo.descriptorPool = poolToUse;

    VK_CHECK(vkAllocateDescriptorSets(device, &allocInfo, &ds));
  }

  readyPools.push_back(poolToUse);
  return ds;
}

// Descriptor writer

void DescriptorWriter::writeBuffer(
  int binding,
  VkBuffer buffer,
  size_t size,
  size_t offset,
  VkDescriptorType type
) {
  VkDescriptorBufferInfo& info = bufferInfos.emplace_back(
    VkDescriptorBufferInfo{.buffer = buffer, .offset = offset, .range = size}
  );

  VkWriteDescriptorSet write = {
    .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
    .dstSet = VK_NULL_HANDLE, // Empty for now until we need to write to it
    .dstBinding = (uint32_t)binding,
    .descriptorCount = 1,
    .descriptorType = type,
    .pBufferInfo = &info
  };

  writes.push_back(write);
}

void DescriptorWriter::writeImage(
  int binding,
  VkImageView image,
  VkSampler sampler,
  VkImageLayout layout,
  VkDescriptorType type
) {
  VkDescriptorImageInfo& info = imageInfos.emplace_back(
    VkDescriptorImageInfo{
      .sampler = sampler, .imageView = image, .imageLayout = layout
    }
  );

  VkWriteDescriptorSet write = {
    .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
    .dstSet = VK_NULL_HANDLE, // left empty for now until we need to write it
    .dstBinding = (uint32_t)binding,
    .descriptorCount = 1,
    .descriptorType = type,
    .pImageInfo = &info
  };

  writes.push_back(write);
}

void DescriptorWriter::clear() {
  imageInfos.clear();
  writes.clear();
  bufferInfos.clear();
}

void DescriptorWriter::updateSet(
  VkDevice device,
  VkDescriptorSet set
) {
  for (VkWriteDescriptorSet& write : writes) {
    write.dstSet = set;
  }

  vkUpdateDescriptorSets(
    device, (uint32_t)writes.size(), writes.data(), 0, nullptr
  );
}
#endif
#endif
