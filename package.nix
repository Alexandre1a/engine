{ lib
, stdenv
, fetchFromGitHub
, fetchgit
, cmake
, ninja
, pkg-config
, glfw3
, glm
, vulkan-headers
, vulkan-loader
, vulkan-utility-libraries
, vulkan-memory-allocator
, vk-bootstrap
, fmt
, cli11
, glslang
, shader-slang
, simdjson
}:

let
  fs = lib.fileset;
  fastgltf = fetchFromGitHub {
    owner = "spnda";
    repo = "fastgltf";
    rev = "v0.8.0";
    hash = "sha256-nPkVMrve1+04XRpSswBqjlSurliCFBRxR8Zxy4xZ5pE=";
  };
  imgui = fetchgit {
      url = "https://git.alexdelcamp.fr/Alexandre_1a/imgui.git";
      rev = "d7cce3ad5070bbdbbd7a39335c0c1e90071211d0";
      hash = "sha256-2v085YFc17aj96YlOc4Fp8sJUHUmjRU8X54FnuqKrgc=";
  };
in
stdenv.mkDerivation {
  pname = "vulkan-engine";
  version = "0.1.0";
  src = ./.;

  postUnpack = ''
      # include/ peut ne pas exister du tout dans la copie flake
      # (cas de figure ici), donc on le crée.
      mkdir -p $sourceRoot/include

      # On remplace les dossiers vides (ou absents) par les vraies sources
      rm -rf $sourceRoot/include/imgui $sourceRoot/include/CLI11
      cp -r ${imgui}             $sourceRoot/include/imgui

      # Autorise le write sur l'arbre : CMake va générer des fichiers
      chmod -R u+w $sourceRoot
    '';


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
    vulkan-utility-libraries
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

    # Les binaires sont relatifs au répertoire de build (cwd = $sourceRoot/build)
    cp engine/engine $out/bin/engine
    cp server/server $out/bin/server

    # Shaders compilés (glslang/slang) — générés dans engine/shaders
    if [ -d engine/shaders ]; then
      cp -r engine/shaders $out/bin/shaders
    fi

    # Assets copiés par addBinary() : modèles et textures
    if [ -d engine/models ]; then
      cp -r engine/models $out/bin/models
    fi
    if [ -d engine/textures ]; then
      cp -r engine/textures $out/bin/textures
    fi

    # Fichiers annexes produits au runtime / par addBinary
    [ -f engine/LICENSE ] && cp engine/LICENSE $out/bin/LICENSE

    runHook postInstall
  '';

  meta.mainProgram = "engine";
}
