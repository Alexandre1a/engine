#ifndef LOADER_H
#define LOADER_H
// Header
// Custom includes
#include "Common/Types.h"
// Other includes
#include <cstdint>
#include <filesystem>
#include <memory>
#include <unordered_map>

// Stucts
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

// Forward declaration

class Engine;

#endif

#ifdef LOADER_IMPL
#ifndef LOADER_IMPL_H
  #define LOADER_IMPL_H
  // Main code file
  // Includes
  #include <fastgltf/core.hpp>
  #include <fastgltf/glm_element_traits.hpp>
  #include <fastgltf/tools.hpp>
  #include <fastgltf/types.hpp>

constexpr bool OverrideColors = true;

std::optional<std::vector<std::shared_ptr<MeshAsset>>> loadGltfMeshes(
  Engine* engine,
  std::filesystem::path filePath
) {
  // Todo:
  // Use util functions for attributes
  auto& logger = engine->_logger; // Uses the main logger
  logger.logAll(
    LogModule::ENGINE, LogLevel::EINFO, "Loading GLTF: {}", filePath.string()
  );

  fastgltf::Parser parser;
  fastgltf::Asset gltf;
  auto data = fastgltf::GltfDataBuffer::FromPath(filePath);

  constexpr auto gltfOptions{fastgltf::Options::LoadExternalBuffers};

  auto load = parser.loadGltf(data.get(), filePath.parent_path(), gltfOptions);

  // Debug things
  #ifdef DEBUG
  if (fastgltf::validate(load.get()) != fastgltf::Error::None) {
    logger.logFatal(LogModule::ENGINE, "GLTF file is not up to spec !");
  }
  #endif

  if (load) {
    gltf = std::move(load.get());
  } else {
    logger.logFatal(
      LogModule::ENGINE,
      "Failed to load gltf: {}",
      fastgltf::to_underlying(load.error())
    );
  }

  std::vector<std::shared_ptr<MeshAsset>> meshes;
  // Use the same vectors for all meshes
  // so that the memory doesn't reallocate
  // as often

  std::vector<uint32_t> indices;
  std::vector<Vertex> vertices;

  // Now, some gltf gymnastics to get data into the correct buffers.
  /*
  ====================================
  The following comments are notes,
  to help me build the loader,
  based on the new fastgltf api
  (the vkguide is using an older api)
  ====================================
  By reading the vkguide, I can see that
  he's iterating on "gltf" which is an Asset.
  In the official docs, it is stated we can get direct
  references to the Asset class, using pointers (->)
  For exemple with buffers: asset->buffers
  */
  for (fastgltf::Mesh& mesh : gltf.meshes) { // Perhaps error ?
    MeshAsset newmesh;

    newmesh.name = mesh.name;

    // Clear the arrays for memory optimizations
    indices.clear();
    vertices.clear();

    for (auto&& p : mesh.primitives) { // 100% Error, use pointers ig ?
      GeoSurface newSurface;
      newSurface.startIndex = (uint32_t)indices.size();
      newSurface.count =
        (uint32_t)gltf.accessors[p.indicesAccessor.value()].count;

      size_t initialVTX = vertices.size();

      // -- Indices --
      {
        fastgltf::Accessor& indexAccessor =
          gltf.accessors[p.indicesAccessor.value()];
        indices.reserve(
          indices.size() + indexAccessor.count
        ); // Memory alloc ig ?

        fastgltf::iterateAccessor<std::uint32_t>(
          gltf, indexAccessor, [&](std::uint32_t idx) {
            indices.push_back(idx + initialVTX);
          }
        );
      }

      // -- Vertex Positions --
      {
        auto posIt = p.findAttribute("POSITION");
        if (posIt == p.attributes.end()) {
          logger.logFatal(
            LogModule::ENGINE, "Primitive without POSITION attribute"
          );
          return std::nullopt;
        }
        fastgltf::Accessor& posAccessor = gltf.accessors[posIt->accessorIndex];
        vertices.resize(vertices.size() + posAccessor.count);

        fastgltf::iterateAccessorWithIndex<glm::vec3>(
          gltf, posAccessor, [&](glm::vec3 v, size_t index) {
            Vertex newvtx;
            newvtx.position = v;
            newvtx.normal = {1.0f, 0.0f, 0.0f};
            newvtx.color = glm::vec4(1.0f);
            newvtx.uv_x = 0.0f;
            newvtx.uv_y = 0.0f;
            vertices[initialVTX + index] = newvtx;
          }
        );
      }

      // --- Normals ---
      if (auto normals = p.findAttribute("NORMAL");
          normals != p.attributes.end()) {
        fastgltf::iterateAccessorWithIndex<glm::vec3>(
          gltf,
          gltf.accessors[normals->accessorIndex],
          [&](glm::vec3 v, size_t index) {
            vertices[initialVTX + index].normal = v;
          }
        );
      }

      // --- UVs ---
      if (auto uv = p.findAttribute("TEXCOORD_0"); uv != p.attributes.end()) {
        fastgltf::iterateAccessorWithIndex<glm::vec2>(
          gltf,
          gltf.accessors[uv->accessorIndex],
          [&](glm::vec2 v, size_t index) {
            vertices[initialVTX + index].uv_x = v.x;
            vertices[initialVTX + index].uv_y = v.y;
          }
        );
      }

      // --- Vertex Colors ---
      if (auto colors = p.findAttribute("COLOR_0");
          colors != p.attributes.end()) {
        fastgltf::iterateAccessorWithIndex<glm::vec4>(
          gltf,
          gltf.accessors[colors->accessorIndex],
          [&](glm::vec4 v, size_t index) {
            vertices[initialVTX + index].color = v;
          }
        );
      }

      newmesh.surfaces.push_back(newSurface);
    }

    // Display vertex normals
    if (OverrideColors) {
      for (Vertex& vtx : vertices) {
        vtx.color = glm::vec4(vtx.normal, 1.0f);
      }
    }
    newmesh.meshBuffers = engine->uploadMesh(indices, vertices);
    meshes.emplace_back(std::make_shared<MeshAsset>(std::move(newmesh)));
  }

  return meshes;
}

#endif
#endif
