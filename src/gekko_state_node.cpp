#include "gekko_state_node.h"

#include "gekko.h"

using namespace godot;

void GekkoStateNode::advance() {}

void GekkoStateNode::post_advance() {}

void GekkoStateNode::pre_load() {}

void GekkoStateNode::post_load() {}

Array GekkoStateNode::save_state() const {
    return Array();
}

void GekkoStateNode::load_state(const Array& state) {}

void GekkoStateNode::_notification(int what) {
    if (what == NOTIFICATION_ENTER_TREE || what == NOTIFICATION_EXIT_TREE) {
        Gekko::get_singleton()->notify_sync_nodes_changed();
    }
}

void GekkoStateNode::_bind_methods() {}
