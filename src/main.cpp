#define ENGINE_IMPL
#include "engine/engine.h"


int main(int argc, char* argv[]) {
  Engine engine;

  engine.init();

  engine.run();

  engine.cleanup();

  return 0;
}
