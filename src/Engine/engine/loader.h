#ifndef LOADER_H
#define LOADER_H
// Header
// Custom includes
#include "Common/Types.h"
// Other includes
#include <cstdint>
#include <unordered_map>
#include <filesystem>

// Stucts
struct GeoSurface {
  uint32_t startIndex;
  uint32_t count;
};

struct MeshAsset {
  std::string name;

  std::vector<GeoSurface> surfaces;
  GPUMeshBuffers meshBuffers;
};

// Forward declaration

class Engine;

#endif

#ifdef LOADER_IMPL
#ifndef LOADER_IMPL_H
#define LOADER_IMPL_H
// Main code file
// Includes
#include <fastgltf/core.hpp>
#include <fastgltf/types.hpp>
#include <fastgltf/glm_element_traits.hpp>
#include <fastgltf/tools.hpp>


std::optional<std::vector<std::shared_ptr<MeshAsset>>> loadGltfMeshes(
  Engine* engine,
  std::filesystem::path filePath
) {
  auto& logger = engine->_logger; // Uses the main logger
  logger.logAll(LogModule::ENGINE, LogLevel::EINFO, "Loading GLTF: {}", filePath.string());

  fastgltf::Parser parser;
  fastgltf::Asset gltf;
  auto data = fastgltf::GltfDataBuffer::FromPath(filePath);

  constexpr auto gltfOptions {
    fastgltf::Options::LoadExternalBuffers
  };

  auto load = parser.loadGltf(
    data.get(),
    filePath.parent_path(),
    gltfOptions
  );

  if(load) {
    gltf = std::move(load.get());
  } else {
    logger.logFatal(LogModule::ENGINE, "Failed to load gltf: {}", fastgltf::to_underlying(load.error()));
  }

  std::vector<std::shared_ptr<MeshAsset>> meshes;
  // Use the same vectors for all meshes
  // so that the memory doesn't reallocate
  // as often

  std::vector<uint32_t> indices;
  std::vector<Vertex>   vertices;

  // Now, some gltf gymnastics to get data into the correct buffers.


  // Debug things
  return meshes;
}

#endif
#endif
