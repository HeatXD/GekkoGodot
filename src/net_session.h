#pragma once

#include <gekkonet.h>

namespace godot {

class NetSession {
  public:
    explicit NetSession(GekkoSessionType type);
    ~NetSession();

    NetSession(const NetSession&) = delete;
    NetSession& operator=(const NetSession&) = delete;

    ::GekkoSession* get() const;

  private:
    ::GekkoSession* session = nullptr;
};

} // namespace godot
