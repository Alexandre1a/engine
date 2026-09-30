{ lib
, stdenv
, fetchFromGitHub
, cmake
, ninja
, pkg-config
, glfw3
, glm
, vulkan-headers
, vulkan-loader
, vulkan-memory-allocator
, vk-bootstrap
, fmt
, cli11
, glslang
, shader-slang
, simdjson
}:

let
  fastgltf = fetchFromGitHub {
    owner = "spnda";
    repo = "fastgltf";
    rev = "v0.8.0";
    hash = "sha256-nPkVMrve1+04XRpSswBqjlSurliCFBRxR8Zxy4xZ5pE=";
  };
in
stdenv.mkDerivation {
  pname = "vulkan-engine";
  version = "0.1.0";
  src = builtins.path {
    path = ./.;
    name = "vulkan-engine-source";
    filter = path: type:
      let base = baseNameOf path;
      in !(builtins.elem base [
        ".git"
        ".direnv"
        "build"
        "result"
        "result-bundle"
        "_deps"
      ]);
  };

  nativeBuildInputs = [
    cmake
    ninja
    pkg-config
    glslang
    shader-slang
  ];

  buildInputs = [
    glfw3
    glm
    vulkan-headers
    vulkan-loader
    vk-bootstrap
    vulkan-memory-allocator
    fmt
    cli11
    simdjson
  ];

  cmakeFlags = [
    "-DCMAKE_BUILD_TYPE=Release"
    "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON"
    "-DFETCHCONTENT_SOURCE_DIR_FASTGLTF=${fastgltf}"
    "-DFETCHCONTENT_FULLY_DISCONNECTED=ON"
  ];

  installPhase = ''
    runHook preInstall
    mkdir -p $out/bin
    cp build/engine/engine $out/bin/engine
    cp build/server/server $out/bin/server
    if [ -d build/engine/shaders ]; then
      cp -r build/engine/shaders $out/bin/shaders
    fi
    runHook postInstall
  '';

  meta.mainProgram = "engine";
}
