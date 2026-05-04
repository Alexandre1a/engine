#ifndef DESCRIPTORS_H
#define DESCRIPTORS_H
// Header
// Other includes
#include "types.h"
#include <cstdint>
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
  fmt::println("Adding a descriptor set binding...");
  #endif
  VkDescriptorSetLayoutBinding newBind {
    .binding          = binding,
    .descriptorType   = type,
    .descriptorCount  = 1
  };

  bindings.push_back(newBind);
}

void DescriptorLayoutBuilder::clear() {
  #ifdef DEBUG
  fmt::println("Clearing a descriptor set...");
  #endif

  bindings.clear();


}

VkDescriptorSetLayout DescriptorLayoutBuilder::build (
  VkDevice device,
  VkShaderStageFlags shaderStages,
  void* pNext = nullptr,
  VkDescriptorSetLayoutCreateFlags flags = 0
) {
  #ifdef DEBUG
  fmt::println("Building a descriptor set...");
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

  VkDescriptorSet set;

  VK_CHECK(
    vkCreateDescriptorSetLayout(
      device,
      &info,
      nullptr,
      &set
    )
  );

  return  set;

}

#endif
#endif
