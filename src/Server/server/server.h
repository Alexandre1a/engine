#ifndef SERVER_H
#define SERVER_H
// Normal header

class GameServer {
  public:
    void init(); // Wrapper to the init function in the init class

    void cleanup(); // Wrapper to the cleanup function in the init class
  private:
};

#endif

#ifdef SERVER_IMPL
#ifndef SERVER_IMPL_H
  #define SERVER_IMPL_H
  // Implementation

  #include "init.h"

void GameServer::init() {
  // GameServerInit::init();
}

#endif
#endif
