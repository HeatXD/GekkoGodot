#include "net_session.h"

namespace godot {

NetSession::NetSession(GekkoSessionType type) {
    gekko_create(&session, type);
}

NetSession::~NetSession() {
    gekko_destroy(&session);
}

::GekkoSession* NetSession::get() const {
    return session;
}

} // namespace godot
