#include "gekko.h"

#include "gekko_session.h"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

Gekko* Gekko::singleton = nullptr;

Gekko::Gekko() {
    singleton = this;
}

Gekko::~Gekko() {
    if (singleton == this) {
        singleton = nullptr;
    }
}

Gekko* Gekko::get_singleton() {
    return singleton;
}

void Gekko::set_running_session(GekkoSession* running) {
    if (session && session != running) {
        UtilityFunctions::push_error("Only one GekkoSession can run at a time. Stop the running "
                                     "one before starting another.");
    }

    session = running;
}

void Gekko::clear_running_session(GekkoSession* stopped) {
    if (session == stopped) {
        session = nullptr;
    }
}

GekkoSession* Gekko::get_session() const {
    return session;
}

int Gekko::get_tick() const {
    return session ? session->get_tick() : 0;
}

bool Gekko::is_resimulating() const {
    return session && session->is_resimulating();
}

Ref<GekkoInput> Gekko::get_input(int handle) const {
    if (!require_session("get_input")) {
        return Ref<GekkoInput>();
    }

    return session->get_input(handle);
}

int64_t Gekko::randi() {
    if (!require_session("randi")) {
        return 0;
    }

    return session->get_random().next();
}

int64_t Gekko::randi_range(int64_t from, int64_t to) {
    if (!require_session("randi_range")) {
        return from;
    }

    return session->get_random().range(from, to);
}

double Gekko::randf() {
    if (!require_session("randf")) {
        return 0.0;
    }

    return session->get_random().unit();
}

void Gekko::notify_sync_nodes_changed() {
    if (session) {
        session->mark_sync_nodes_changed();
    }
}

bool Gekko::require_session(const char* method) const {
    if (session) {
        return true;
    }

    UtilityFunctions::push_error(vformat("Gekko.%s() needs a running GekkoSession.", method));
    return false;
}

void Gekko::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_session"), &Gekko::get_session);
    ClassDB::bind_method(D_METHOD("get_tick"), &Gekko::get_tick);
    ClassDB::bind_method(D_METHOD("is_resimulating"), &Gekko::is_resimulating);
    ClassDB::bind_method(D_METHOD("get_input", "handle"), &Gekko::get_input);
    ClassDB::bind_method(D_METHOD("randi"), &Gekko::randi);
    ClassDB::bind_method(D_METHOD("randi_range", "from", "to"), &Gekko::randi_range);
    ClassDB::bind_method(D_METHOD("randf"), &Gekko::randf);

    ADD_PROPERTY(PropertyInfo(Variant::INT, "tick", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NONE),
                 "",
                 "get_tick");
    ADD_PROPERTY(PropertyInfo(Variant::OBJECT,
                              "session",
                              PROPERTY_HINT_NODE_TYPE,
                              "GekkoSession",
                              PROPERTY_USAGE_NONE),
                 "",
                 "get_session");
}
