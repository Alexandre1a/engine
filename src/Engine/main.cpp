/*
Copyright Alexandre Delcamp-Enache, 2026
Based on vkguide.dev
See engine.h for extensive documentation
Also, checkout the roadmap
*/
#include <fmt/base.h>
#include <optional>
#define ENGINE_IMPL
#include "engine/engine.h"

#include "CLI/CLI.hpp"

class ArgHandler {
  public:
    CLI::App _app{};
    // All options
    bool _listGPU{false};
    EngineConfig config{};

    void buildArgs() {
      // Main options/flags
      _app.add_flag(
        "--list-gpu, -l",
        _listGPU,
        "Lists available Graphics cards, useful for debugging"
      );
      _app.set_version_flag("--version, -v", BUILD_ID);

      // Help
      _app.set_help_flag("--help, -h", "Print help");

      // Run
      _app.add_option("--gpu, -g", config.gpuIndex, "Manually select a GPU");
      _app.add_option(
        "--model, -m", config.modelPath, "Overwrites the default model"
      );
      _app.add_option(
        "--cubes", config.cubes, "The ammount of cubes displayed"
      );
    }

    // Returns an exit code if the program must stop, nullopt otherwise
    std::optional<int> dispatch(
      int argc,
      char* argv[]
    ) {
      try {
        _app.parse(argc, argv);
      } catch (const CLI::ParseError& e) {
        return _app.exit(e); // help, version or error
      }
      return std::nullopt;
    }

    void printHelp() {
      fmt::println("{}", _app.help());
    }
};

int main(
  int argc,
  char* argv[]
) {
  // Classes we need
  Engine engine{};
  ArgHandler handler{};

  // Exemple of overwriting a class value
  // engine._windowExtent = { 67, 67 };

  handler.buildArgs();

  // Handles -h, -v and parsing errors
  if (auto exitCode = handler.dispatch(argc, argv))
    return *exitCode;

  if (handler._listGPU) {
    engine.getAvailableGPU();
    return 0;
  }

  fmt::println("Ran the app");
  engine.parseConfig(handler.config);
  engine.init();
  engine.run();
  engine.cleanup();

  return 0;
}
