#ifndef LOADER_H
#define LOADER_H
// Header
// Custom includes
#include "Common/Types.h"
// Other includes
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

// Stucts
// Forward declaration

class Engine;

#endif

#ifdef LOADER_IMPL
#ifndef LOADER_IMPL_H
  #define LOADER_IMPL_H
  // Main code file
  // Includes
  #include "Common/Types.h"
  #include <fastgltf/core.hpp>
  #include <fastgltf/glm_element_traits.hpp>
  #include <fastgltf/tools.hpp>
  #include <fastgltf/types.hpp>

constexpr bool OverrideColors = true;

void LoadedGLTF::Draw(
  const glm::mat4& topMatrix,
  DrawContext& ctx
) {
  // create renderables from the scenenodes
  for (auto& n : topNodes) {
    n->Draw(topMatrix, ctx);
  }
}

void LoadedGLTF::clearAll() {
  VkDevice dv = creator->_device;

  descriptorPool.destroyPools(dv);
  creator->destroyBuffer(materialDataBuffer);

  for (auto& [k, v] : meshes) {

    creator->destroyBuffer(v->meshBuffers.indexBuffer);
    creator->destroyBuffer(v->meshBuffers.vertexBuffer);
  }

  for (auto& [k, v] : images) {

    if (v.image == creator->_errorCheckerboardImage.image) {
      // Don't destroy the default images
      continue;
    }
    creator->destroyImage(v);
  }

  for (auto& sampler : samplers) {
    vkDestroySampler(dv, sampler, nullptr);
  }
}

VkFilter extractFilter(
  fastgltf::Filter filter
) {
  switch (filter) {
  case fastgltf::Filter::Nearest:
  case fastgltf::Filter::NearestMipMapNearest:
  case fastgltf::Filter::NearestMipMapLinear:
    return VK_FILTER_NEAREST;
  default:
    return VK_FILTER_LINEAR;
  }
}

VkSamplerMipmapMode extractMipmapMode(
  fastgltf::Filter filter
) {
  switch (filter) {
  case fastgltf::Filter::NearestMipMapNearest:
  case fastgltf::Filter::LinearMipMapNearest:
    return VK_SAMPLER_MIPMAP_MODE_NEAREST;
  default:
    return VK_SAMPLER_MIPMAP_MODE_LINEAR;
  }
}

std::optional<std::shared_ptr<LoadedGLTF>> loadGltf(
  Engine* engine,
  std::filesystem::path filePath
) {
  auto& logger = engine->_logger; // Uses the main logger
  logger.logAll(
    LogModule::ENGINE, LogLevel::EINFO, "Loading GLTF: {}", filePath.string()
  );
  // Change the path to use /proc/self/exe
  vkutil::patchFSPath(&filePath);

  auto data = fastgltf::GltfDataBuffer::FromPath(filePath);
  if (data.error() != fastgltf::Error::None) {
    logger.logAll(
      LogModule::ENGINE,
      LogLevel::EERROR,
      "Failed to read! {}",
      fastgltf::getErrorMessage(data.error())
    );
    return std::nullopt;
  }

  std::shared_ptr<LoadedGLTF> scene = std::make_shared<LoadedGLTF>();
  scene->creator = engine;

  fastgltf::Parser parser{};
  constexpr auto gltfOptions = fastgltf::Options::DontRequireValidAssetMember |
                               fastgltf::Options::AllowDouble |
                               fastgltf::Options::LoadExternalBuffers |
                               fastgltf::Options::GenerateMeshIndices;

  auto load = parser.loadGltf(data.get(), filePath.parent_path(), gltfOptions);

  if (load.error() != fastgltf::Error::None) {
    logger.logAll(
      LogModule::ENGINE,
      LogLevel::EERROR,
      "Failed to parse gltf file! {}",
      fastgltf::getErrorMessage(load.error())
    );
    return std::nullopt;
  }

  fastgltf::Asset gltf = std::move(load.get());

  LoadedGLTF& file = *scene;

  // At least 1, for files without a material
  const size_t materialCount = std::max<size_t>(gltf.materials.size(), 1);

  std::vector<DescriptorAllocatorGrowable::PoolSizeRatio> sizes = {
    {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 3},
    {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 3},
    {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}
  };
  file.descriptorPool.init(
    engine->_device, static_cast<uint32_t>(materialCount), sizes
  );

  // Samplers
  for (fastgltf::Sampler& sampler : gltf.samplers) {
    VkSamplerCreateInfo info{.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    const auto minFilter =
      sampler.minFilter.value_or(fastgltf::Filter::Nearest);
    info.magFilter =
      extractFilter(sampler.magFilter.value_or(fastgltf::Filter::Nearest));
    info.minFilter = extractFilter(minFilter);
    info.mipmapMode = extractMipmapMode(minFilter);
    info.minLod = 0;
    info.maxLod = VK_LOD_CLAMP_NONE;

    VkSampler newSampler;
    VK_CHECK(vkCreateSampler(engine->_device, &info, nullptr, &newSampler));
    file.samplers.push_back(newSampler);
  }

  // Temporary texture (checkerboard)
  std::vector<AllocatedImage> images(
    gltf.images.size(), engine->_errorCheckerboardImage
  );

  // Materials
  file.materialDataBuffer = engine->createBuffer(
    sizeof(GLTFMetallic_Roughness::MaterialConstants) * materialCount,
    VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
    VMA_MEMORY_USAGE_CPU_TO_GPU
  );
  auto* constantsData = static_cast<GLTFMetallic_Roughness::MaterialConstants*>(
    file.materialDataBuffer.info.pMappedData
  );

  std::vector<std::shared_ptr<GLTFMaterial>> materials;
  uint32_t dataIndex = 0;

  for (fastgltf::Material& mat : gltf.materials) {
    auto newMat = std::make_shared<GLTFMaterial>();
    materials.push_back(newMat);
    file.materials[mat.name.c_str()] = newMat;

    GLTFMetallic_Roughness::MaterialConstants constants{};
    for (int i = 0; i < 4; i++) {
      constants.colorFactors[i] = mat.pbrData.baseColorFactor[i];
    }
    constants.metalRoughFactors.x = mat.pbrData.metallicFactor;
    constants.metalRoughFactors.y = mat.pbrData.roughnessFactor;
    constantsData[dataIndex] = constants;

    const MaterialPass passType = mat.alphaMode == fastgltf::AlphaMode::Blend
                                    ? MaterialPass::Transparent
                                    : MaterialPass::MainColor;

    GLTFMetallic_Roughness::MaterialResources resources{};
    resources.colorImage = engine->_whiteImage;
    resources.colorSampler = engine->_defaultSamplerLinear;
    resources.metalRoughImage = engine->_whiteImage;
    resources.metalRoughSampler = engine->_defaultSamplerLinear;
    resources.dataBuffer = file.materialDataBuffer.buffer;
    resources.dataBufferOffset = static_cast<uint32_t>(
      dataIndex * sizeof(GLTFMetallic_Roughness::MaterialConstants)
    );

    if (mat.pbrData.baseColorTexture.has_value()) {
      const auto& texture =
        gltf.textures[mat.pbrData.baseColorTexture->textureIndex];
      if (texture.imageIndex.has_value()) {
        resources.colorImage = images[texture.imageIndex.value()];
      }
      if (texture.samplerIndex.has_value()) {
        resources.colorSampler = file.samplers[texture.samplerIndex.value()];
      }
    }

    newMat->data = engine->metalRoughMaterial.writeMaterial(
      engine->_device, passType, resources, file.descriptorPool
    );
    dataIndex++;
  }

  // Fallback material for primitives that don't have one
  auto fallback = std::make_shared<GLTFMaterial>(engine->defaultData);

  // Meshes
  std::vector<uint32_t> indices;
  std::vector<Vertex> vertices;

  for (fastgltf::Mesh& mesh : gltf.meshes) {
    auto newMesh = std::make_shared<MeshAsset>();
    newMesh->name = mesh.name.c_str();
    file.allMeshes.push_back(newMesh);
    file.meshes[mesh.name.c_str()] = newMesh;

    indices.clear();
    vertices.clear();

    for (auto&& p : mesh.primitives) {
      auto* position = p.findAttribute("POSITION");
      if (position == p.attributes.end() || !p.indicesAccessor.has_value()) {
        continue;
      }

      fastgltf::Accessor& indexAccessor =
        gltf.accessors[p.indicesAccessor.value()];

      GeoSurface surface;
      surface.startIndex = static_cast<uint32_t>(indices.size());
      surface.count = static_cast<uint32_t>(indexAccessor.count);

      const size_t firstVertex = vertices.size();

      indices.reserve(indices.size() + indexAccessor.count);
      fastgltf::iterateAccessor<std::uint32_t>(
        gltf, indexAccessor, [&](std::uint32_t idx) {
          indices.push_back(static_cast<uint32_t>(idx + firstVertex));
        }
      );

      fastgltf::Accessor& posAccessor = gltf.accessors[position->accessorIndex];
      vertices.resize(firstVertex + posAccessor.count);
      fastgltf::iterateAccessorWithIndex<glm::vec3>(
        gltf, posAccessor, [&](glm::vec3 v, size_t i) {
          Vertex vtx{};
          vtx.position = v;
          vtx.normal = {1, 0, 0};
          vtx.color = glm::vec4{1.f};
          vertices[firstVertex + i] = vtx;
        }
      );

      if (auto* a = p.findAttribute("NORMAL"); a != p.attributes.end()) {
        fastgltf::iterateAccessorWithIndex<glm::vec3>(
          gltf, gltf.accessors[a->accessorIndex], [&](glm::vec3 v, size_t i) {
            vertices[firstVertex + i].normal = v;
          }
        );
      }

      if (auto* a = p.findAttribute("TEXCOORD_0"); a != p.attributes.end()) {
        fastgltf::iterateAccessorWithIndex<glm::vec2>(
          gltf, gltf.accessors[a->accessorIndex], [&](glm::vec2 v, size_t i) {
            vertices[firstVertex + i].uv_x = v.x;
            vertices[firstVertex + i].uv_y = v.y;
          }
        );
      }

      if (auto* a = p.findAttribute("COLOR_0"); a != p.attributes.end()) {
        fastgltf::Accessor& colorAccessor = gltf.accessors[a->accessorIndex];
        // COLOR_0 can be RGB or RGBA
        if (colorAccessor.type == fastgltf::AccessorType::Vec3) {
          fastgltf::iterateAccessorWithIndex<glm::vec3>(
            gltf, colorAccessor, [&](glm::vec3 v, size_t i) {
              vertices[firstVertex + i].color = glm::vec4(v, 1.f);
            }
          );
        } else {
          fastgltf::iterateAccessorWithIndex<glm::vec4>(
            gltf, colorAccessor, [&](glm::vec4 v, size_t i) {
              vertices[firstVertex + i].color = v;
            }
          );
        }
      }

      surface.material = p.materialIndex.has_value()
                           ? materials[p.materialIndex.value()]
                           : fallback;
      newMesh->surfaces.push_back(surface);
    }

    newMesh->meshBuffers = engine->uploadMesh(indices, vertices);
  }

  // Nodes
  std::vector<std::shared_ptr<Node>> nodes;

  for (fastgltf::Node& node : gltf.nodes) {
    std::shared_ptr<Node> newNode;
    if (node.meshIndex.has_value()) {
      auto meshNode = std::make_shared<MeshNode>();
      meshNode->mesh = file.allMeshes[*node.meshIndex];
      newNode = meshNode;
    } else {
      newNode = std::make_shared<Node>();
    }

    nodes.push_back(newNode);
    file.nodes[node.name.c_str()] = newNode;

    std::visit(
      fastgltf::visitor{
        [&](const fastgltf::math::fmat4x4& matrix) {
          std::memcpy(&newNode->localTransform, matrix.data(), sizeof(matrix));
        },
        [&](const fastgltf::TRS& t) {
          const glm::vec3 tl(
            t.translation[0], t.translation[1], t.translation[2]
          );
          // glm::quat wants (w, x, y, z), but gltf stores (x, y, z, w)
          const glm::quat rot(
            t.rotation[3], t.rotation[0], t.rotation[1], t.rotation[2]
          );
          const glm::vec3 sc(t.scale[0], t.scale[1], t.scale[2]);

          newNode->localTransform = glm::translate(glm::mat4(1.f), tl) *
                                    glm::toMat4(rot) *
                                    glm::scale(glm::mat4(1.f), sc);
        }
      },
      node.transform
    );
  }

  // Hierachy
  for (size_t i = 0; i < gltf.nodes.size(); i++) {
    for (auto c : gltf.nodes[i].children) {
      nodes[i]->children.push_back(nodes[c]);
      nodes[c]->parent = nodes[i];
    }
  }

  for (auto& node : nodes) {
    if (node->parent.expired()) {
      file.topNodes.push_back(node);
      node->refreshTransform(glm::mat4{1.f});
    }
  }

  return scene;
}

#endif
#endif
