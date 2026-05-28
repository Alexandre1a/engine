#ifndef PIPELINES_H
#define PIPELINES_H
// Normal header

#include "Common/Types.h"
#include <cstddef>
#include <cstdint>
#include <fmt/base.h>
#include <vector>
#include <vulkan/vulkan_core.h>

namespace vkutil {
  bool loadShaderModule(
    const char* filePath,
    VkDevice device,
    VkShaderModule* outShaderModule
  );
};

#endif

#ifdef PIPELINES_IMPL
#ifndef PIPELINES_IMPL_H
#define PIPELINES_IMPL_H
// Implementation
// Imports
#include <fstream>

// Custom imports
#include "initializers.h"

namespace vkutil {
  bool loadShaderModule(
    const char* filePath,
    VkDevice device,
    VkShaderModule* outShaderModule
  ) {
    #ifdef DEBUG
    fmt::println("[Engine:Utils] Loading shader located at {}...", filePath);
    #endif
    // Open the file, with the cursor at the end
    std::ifstream file(
      filePath,
      std::ios::ate | std::ios::binary
    );

    if (!file.is_open()) {
      return false;
    }

    // Find the size of the file by looking
    // at the cursor
    size_t fileSize = (size_t)file.tellg();

    // Allocate a big enough vector to suit SPIR-V
    std::vector<uint32_t> buffer(fileSize/ sizeof(uint32_t));

    file.seekg(0); // Put the cursor at the begining

    // Load the file in the buffer
    file.read((char*)buffer.data(), fileSize);

    file.close();

    // Create the shader module
    VkShaderModuleCreateInfo createInfo {
      .sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
      .pNext    = nullptr,
      .codeSize = buffer.size() * sizeof(uint32_t), // Convert to bytes
      .pCode    = buffer.data()
    };

    // Check that everything went well
    VkShaderModule shaderModule;

    if (vkCreateShaderModule(
      device,
      &createInfo,
      nullptr,
      &shaderModule
    ) != VK_SUCCESS){
      return false;
    }
    *outShaderModule = shaderModule;

    #ifdef DEBUG
    fmt::println("[Engine:Utils] Shader loaded from {} and size {}", filePath, fileSize);
    #endif

    return true;
    }
};


#endif
#endif
