/*
 Todo:
 Create a temporary struct, to have the correct structure
 then copy it to the class member
*/
#ifndef PIPELINES_H
#define PIPELINES_H
// Normal header

#include "Common/Logger.h"
#include "Common/Types.h"
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fmt/base.h>
#include <vector>

namespace vkutil {
bool loadShaderModule(
  std::filesystem::path filePath,
  VkDevice device,
  VkShaderModule* outShaderModule
);

void patchFSPath(std::filesystem::path* path);
}; // namespace vkutil

class PipelineBuilder {
  public:
    std::vector<VkPipelineShaderStageCreateInfo> _shaderStages;

    VkPipelineInputAssemblyStateCreateInfo _inputAssembly;
    VkPipelineRasterizationStateCreateInfo _rasterizer;
    VkPipelineColorBlendAttachmentState _colorBlendAttachment;
    VkPipelineMultisampleStateCreateInfo _multisampling;
    VkPipelineLayout _pipelineLayout;
    VkPipelineDepthStencilStateCreateInfo _depthStencil;
    VkPipelineRenderingCreateInfo _renderInfo;
    VkFormat _colorAttachmentFormat;

    PipelineBuilder() {
      clear();
    }

    void clear();

    VkPipeline buildPipeline(VkDevice device);

    void setShaders(
      VkShaderModule vertexShader,
      VkShaderModule fragmentShader
    );

    void setInputTopology(VkPrimitiveTopology topology);

    void setPolygonMode(VkPolygonMode mode);

    void setCullMode(
      VkCullModeFlags cullMode,
      VkFrontFace frontFace
    );

    void setMultisamplingNone();

    void enableBlendingAdditive();
    void enableBlendingAlphaBlend();
    void disableBlending();

    void setColorAttachmentFormat(VkFormat format);

    void setDepthFormat(VkFormat format);

    void disableDepthtest();
    void enableDepthtest(
      bool depthWriteEnable,
      VkCompareOp op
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

bool vkutil::loadShaderModule(
  std::filesystem::path filePath,
  VkDevice device,
  VkShaderModule* outShaderModule
) {
  #ifdef DEBUG
  logger.logConsole(
    LogModule::ENGINE,
    LogLevel::EINFO,
    "Loading shader located at {}...",
    filePath.string()
  );
  #endif
  // Backup the path
  std::filesystem::path backupPath = filePath;
  // Patch the path
  vkutil::patchFSPath(&filePath);
  // Open the file, with the cursor at the end
  std::ifstream file(filePath, std::ios::ate | std::ios::binary);

  if (!file.is_open()) {
    return false;
  }

  // Find the size of the file by looking
  // at the cursor
  size_t fileSize = (size_t)file.tellg();

  // Allocate a big enough vector to suit SPIR-V
  std::vector<uint32_t> buffer(fileSize / sizeof(uint32_t));

  file.seekg(0); // Put the cursor at the begining

  // Load the file in the buffer
  file.read((char*)buffer.data(), fileSize);

  file.close();

  // Create the shader module
  VkShaderModuleCreateInfo createInfo{
    .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
    .pNext = nullptr,
    .codeSize = buffer.size() * sizeof(uint32_t), // Convert to bytes
    .pCode = buffer.data()
  };

  // Check that everything went well
  VkShaderModule shaderModule;

  if (vkCreateShaderModule(device, &createInfo, nullptr, &shaderModule) !=
      VK_SUCCESS) {
    return false;
  }
  *outShaderModule = shaderModule;

  #ifdef DEBUG
  logger.logRAM(
    LogModule::ENGINE,
    LogLevel::EINFO,
    "Shader loaded from {} and size {} KiB",
    backupPath.string(),
    (float)fileSize / 1000
  );
  #endif

  return true;
}

void vkutil::patchFSPath(
  std::filesystem::path* path
) {
  std::filesystem::path root =
    std::filesystem::read_symlink("/proc/self/exe").parent_path();
  *path = root / *path;
}

void PipelineBuilder::clear() {
  #ifdef DEBUG
  fmt::println("[PipelineBuilder] Clearing pipeline...");
  #endif
  // Clear structs
  _inputAssembly = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO
  };

  _rasterizer = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO
  };

  _colorBlendAttachment = {};

  _multisampling = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO
  };

  _pipelineLayout = {};

  _depthStencil = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO
  };

  _renderInfo = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};

  _shaderStages.clear();

  #ifdef DEBUG
  fmt::println("[PipelineBuilder] Pipeline cleared !");
  #endif
}

VkPipeline PipelineBuilder::buildPipeline(
  VkDevice device
) {
  #ifdef DEBUG
  fmt::println("[PipelineBuilder] Building rasterisation pipeline...");
  #endif
  // Make the viewport state from our stored viewport and scissor
  // This makes it that it won't support multiple viewports or scissors
  VkPipelineViewportStateCreateInfo viewportState{
    .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
    .pNext = nullptr,

    .viewportCount = 1,
    .scissorCount = 1
  };

  // Setup placeholder color blending.
  // Need to be changed when using transparent objects, which we aren't rn
  // The blending is "no blend", but we write it to the color attachment
  VkPipelineColorBlendStateCreateInfo colorBlending{
    .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
    .pNext = nullptr,

    .logicOpEnable = VK_FALSE,
    .logicOp = VK_LOGIC_OP_COPY,
    .attachmentCount = 1,
    .pAttachments = &_colorBlendAttachment
  };
  // Completely clear VertexInputStateCreateInfo, as we have no need for it
  VkPipelineVertexInputStateCreateInfo _vertexInputInfo{
    .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO
  };

  // Dynamic Viewport
  VkDynamicState state[] = {
    VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR
  };

  VkPipelineDynamicStateCreateInfo dynamicInfo{
    .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
    .dynamicStateCount = 2,
    .pDynamicStates = &state[0]
  };

  // Build the pipeline
  // Uses all the class members info structs
  VkGraphicsPipelineCreateInfo pipelineInfo{
    .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
    .pNext = &_renderInfo,

    .stageCount = (uint32_t)_shaderStages.size(),
    .pStages = _shaderStages.data(),

    .pVertexInputState = &_vertexInputInfo,
    .pInputAssemblyState = &_inputAssembly,
    .pViewportState = &viewportState,
    .pRasterizationState = &_rasterizer,
    .pMultisampleState = &_multisampling,
    .pDepthStencilState = &_depthStencil,
    .pColorBlendState = &colorBlending,
    .pDynamicState = &dynamicInfo,

    .layout = _pipelineLayout
  };

  // Check the creation of the pipeline
  // I don't use the VK_CHECK()
  // 'cause there might be pipeline-specific options
  VkPipeline newPipeline;

  if (vkCreateGraphicsPipelines(
        device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &newPipeline
      ) != VK_SUCCESS) {
    fmt::println("[PipelineBuilder] Failed to create pipeline !");
    return VK_NULL_HANDLE; // Graphics pipeline failed to be created
  } else {
    return newPipeline;
  }
}

void PipelineBuilder::setShaders(
  VkShaderModule vertexShader,
  VkShaderModule fragmentShader
) {
  _shaderStages.clear();

  _shaderStages.push_back(
    vkinit::pipelineShaderStageCreateInfo(
      VK_SHADER_STAGE_VERTEX_BIT, vertexShader
    )
  );

  _shaderStages.push_back(
    vkinit::pipelineShaderStageCreateInfo(
      VK_SHADER_STAGE_FRAGMENT_BIT, fragmentShader
    )
  );
}

void PipelineBuilder::setInputTopology(
  VkPrimitiveTopology topology
) {
  _inputAssembly.topology = topology;
  // I am not going to use primitive restart rn
  // so I leave it on false
  _inputAssembly.primitiveRestartEnable = VK_FALSE;
}

void PipelineBuilder::setPolygonMode(
  VkPolygonMode mode
) {
  _rasterizer.polygonMode = mode;
  _rasterizer.lineWidth = 1.0f;
}

void PipelineBuilder::setCullMode(
  VkCullModeFlags cullMode,
  VkFrontFace frontFace
) {
  _rasterizer.cullMode = cullMode;
  _rasterizer.frontFace = frontFace;
}

void PipelineBuilder::setMultisamplingNone() {
  _multisampling.sampleShadingEnable = VK_FALSE;
  // Multisampling defaulted to no multisampling (1 sample per pixel)
  _multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
  _multisampling.minSampleShading = 1.0f;
  _multisampling.pSampleMask = nullptr;
  // No alpha to coverage either
  _multisampling.alphaToCoverageEnable = VK_FALSE;
  _multisampling.alphaToOneEnable = VK_FALSE;
}

void PipelineBuilder::enableBlendingAdditive() {
  _colorBlendAttachment.colorWriteMask =
    VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
    VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
  _colorBlendAttachment.blendEnable = VK_TRUE;
  _colorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
  _colorBlendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
  _colorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
  _colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
  _colorBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
  _colorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
}

void PipelineBuilder::enableBlendingAlphaBlend() {
  _colorBlendAttachment.colorWriteMask =
    VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
    VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
  _colorBlendAttachment.blendEnable = VK_TRUE;
  _colorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
  _colorBlendAttachment.dstColorBlendFactor =
    VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
  _colorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
  _colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
  _colorBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
  _colorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
}

void PipelineBuilder::disableBlending() {
  // Default write mask
  _colorBlendAttachment.colorWriteMask =
    VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
    VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
  // No blending
  _colorBlendAttachment.blendEnable = VK_FALSE;
}

void PipelineBuilder::setColorAttachmentFormat(
  VkFormat format
) {
  _colorAttachmentFormat = format;
  // connect the format to the renderInfo  structure
  _renderInfo.colorAttachmentCount = 1;
  _renderInfo.pColorAttachmentFormats = &_colorAttachmentFormat;
}

void PipelineBuilder::setDepthFormat(
  VkFormat format
) {
  _renderInfo.depthAttachmentFormat = format;
}

void PipelineBuilder::disableDepthtest() {
  _depthStencil.depthTestEnable = VK_FALSE;
  _depthStencil.depthWriteEnable = VK_FALSE;
  _depthStencil.depthCompareOp = VK_COMPARE_OP_NEVER;
  _depthStencil.depthBoundsTestEnable = VK_FALSE;
  _depthStencil.stencilTestEnable = VK_FALSE;
  _depthStencil.front = {};
  _depthStencil.back = {};
  _depthStencil.minDepthBounds = 0.0f;
  _depthStencil.maxDepthBounds = 1.0f;
}

void PipelineBuilder::enableDepthtest(
  bool depthWriteEnable,
  VkCompareOp op
) {
  _depthStencil.depthTestEnable = VK_TRUE;
  _depthStencil.depthWriteEnable = depthWriteEnable;
  _depthStencil.depthCompareOp = op;
  _depthStencil.depthBoundsTestEnable = VK_FALSE;
  _depthStencil.stencilTestEnable = VK_FALSE;
  _depthStencil.front = {};
  _depthStencil.back = {};
  _depthStencil.minDepthBounds = 0.0f;
  _depthStencil.maxDepthBounds = 1.0f;
}

#endif
#endif
