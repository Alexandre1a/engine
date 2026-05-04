#ifndef IMAGES_H
#define IMAGES_H
// Normal header
#include "types.h"
#include <cstdint>
#include <vulkan/vulkan_core.h>

namespace vkutil {
  void transitionImage(
    VkCommandBuffer cmd,
    VkImage image,
    VkImageLayout currentLayout,
    VkImageLayout newLayout
  );

  void copyImageToImage(
    VkCommandBuffer cmd,
    VkImage         source,
    VkImage         destination,
    VkExtent2D      srcSize,
    VkExtent2D      dstSize
  );
}

#endif

#ifdef IMAGES_IMPL
#ifndef IMAGES_IMPL_H
#define IMAGES_IMPL_H
// Implementation
#include "initializers.h"

namespace vkutil {
  // Todo :
  // Switch structs to designated initializers
  void transitionImage(
    VkCommandBuffer cmd,
    VkImage image,
    VkImageLayout currentLayout,
    VkImageLayout newLayout
  ) {
    VkImageMemoryBarrier2 imageBarrier {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    imageBarrier.pNext = nullptr;

    imageBarrier.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    imageBarrier.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT;
    imageBarrier.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    imageBarrier.dstAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT | VK_ACCESS_2_MEMORY_READ_BIT;

    imageBarrier.oldLayout = currentLayout;
    imageBarrier.newLayout = newLayout;

    VkImageAspectFlags aspectMask = (newLayout == VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL) ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
    imageBarrier.subresourceRange = vkinit::imageSubresourceRange(aspectMask);
    imageBarrier.image = image;

    VkDependencyInfo depInfo {};
    depInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    depInfo.pNext = nullptr;

    depInfo.imageMemoryBarrierCount = 1;
    depInfo.pImageMemoryBarriers = &imageBarrier;

    vkCmdPipelineBarrier2(cmd, &depInfo);
  }


  void copyImageToImage(
    VkCommandBuffer cmd,
    VkImage         source,
    VkImage         destination,
    VkExtent2D      srcSize,
    VkExtent2D      dstSize
  ) {
    VkImageBlit2 blitRegion {
      .sType          = VK_STRUCTURE_TYPE_IMAGE_BLIT_2,
      .pNext          = nullptr,
      .srcSubresource = {
        .aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
        .mipLevel       = 0,
        .baseArrayLayer = 0,
        .layerCount     = 1,
      },

      .srcOffsets  = {
        VkOffset3D { 0, 0, 0 },
        VkOffset3D {
          (int32_t)srcSize.width,
          (int32_t)srcSize.height,
          1
        }
      },

      .dstSubresource = {
        .aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
        .mipLevel       = 0,
        .baseArrayLayer = 0,
        .layerCount     = 1
      },

      .dstOffsets  = {
        VkOffset3D { 0, 0, 0 },
        VkOffset3D {
          (int32_t)dstSize.width,
          (int32_t)dstSize.height,
          1
        }
      },
    };

    VkBlitImageInfo2 blitInfo = {
      .sType          = VK_STRUCTURE_TYPE_BLIT_IMAGE_INFO_2,
      .pNext          = nullptr,

      .srcImage       = source,
      .srcImageLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,

      .dstImage       = destination,
      .dstImageLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,

      .regionCount    = 1,
      .pRegions       = &blitRegion,
      .filter         = VK_FILTER_LINEAR,
    };

    vkCmdBlitImage2(cmd, &blitInfo);
  }
}

#endif
#endif
