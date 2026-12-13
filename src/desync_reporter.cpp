#include "desync_reporter.h"

#include "gekko_sync.h"
#include "state_codec.h"

#include <algorithm>
#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/time.hpp>

using namespace godot;

static const size_t SNAPSHOT_HISTORY = 128;
static const int TICK_LOG_LENGTH = 600;
static const uint64_t REMOTE_HASHES_TIMEOUT_MSEC = 5000;
static const char* REPORT_DIRECTORY = "user://gekko";

static const int FIRST_NODE_LIST = 2;

static Dictionary node_states(const Array& body) {
    Dictionary states;

    for (int list = FIRST_NODE_LIST; list < body.size(); list++) {
        Array nodes = body[list];
        for (int i = 0; i < nodes.size(); i++) {
            Array entry = nodes[i];
            states[entry[0]] = entry[1];
        }
    }

    return states;
}

static Dictionary hash_states(const Dictionary& states) {
    Dictionary hashes;

    Array paths = states.keys();
    for (int i = 0; i < paths.size(); i++) {
        hashes[paths[i]] = int64_t(StateCodec::hash(states[paths[i]]));
    }

    return hashes;
}

static String entity_path(Node* root, GekkoSync* sync, const String& node_path) {
    if (!sync || !sync->get_parent()) {
        return node_path;
    }

    return String(root->get_path_to(sync->get_parent()));
}

static String property_name(GekkoSync* sync, int index) {
    if (sync && index < sync->get_properties().size()) {
        return sync->get_properties()[index];
    }

    return vformat("property %d", index);
}

static Variant element(const Array& values, int index) {
    return index < values.size() ? values[index] : Variant();
}

static String describe_difference(const String& name,
                                  const Variant& here,
                                  const Variant& there,
                                  const String& here_label,
                                  const String& there_label) {
    return vformat("    %s: %s %s, %s %s\n", name, here, here_label, there, there_label);
}

static String compare_states(GekkoSync* sync,
                             const Array& here,
                             const Array& there,
                             const String& here_label,
                             const String& there_label,
                             PackedStringArray& properties) {
    String details;

    if (here[0] != there[0]) {
        properties.push_back("active");
        details += describe_difference("active", here[0], there[0], here_label, there_label);
    }

    Array here_values = here[1];
    Array there_values = there[1];
    int count = int(std::max(here_values.size(), there_values.size()));
    for (int i = 0; i < count; i++) {
        Variant here_value = element(here_values, i);
        Variant there_value = element(there_values, i);
        if (here_value != there_value) {
            String name = property_name(sync, i);
            properties.push_back(name);
            details += describe_difference(name, here_value, there_value, here_label, there_label);
        }
    }

    Dictionary here_custom = here[2];
    Dictionary there_custom = there[2];
    Dictionary keys = here_custom.duplicate();
    keys.merge(there_custom);
    Array names = keys.keys();
    for (int i = 0; i < names.size(); i++) {
        Variant here_value = here_custom.get(names[i], Variant());
        Variant there_value = there_custom.get(names[i], Variant());
        if (here_value != there_value) {
            properties.push_back(names[i]);
            details +=
                describe_difference(names[i], here_value, there_value, here_label, there_label);
        }
    }

    return details;
}

static String describe_state(GekkoSync* sync, const Array& state, const String& label) {
    String details = vformat("    values %s:\n", label);
    details += vformat("        active = %s\n", state[0]);

    Array values = state[1];
    for (int i = 0; i < values.size(); i++) {
        details += vformat("        %s = %s\n", property_name(sync, i), values[i]);
    }

    Dictionary custom = state[2];
    Array names = custom.keys();
    for (int i = 0; i < names.size(); i++) {
        details += vformat("        %s = %s\n", names[i], custom[names[i]]);
    }

    return details;
}

static String write_report(int tick, const String& text) {
    DirAccess::make_dir_recursive_absolute(REPORT_DIRECTORY);

    String path = vformat("%s/desync_%d.txt", REPORT_DIRECTORY, tick);
    Ref<FileAccess> file = FileAccess::open(path, FileAccess::WRITE);
    if (file.is_null()) {
        return String();
    }

    file->store_string(text);
    return path;
}

Dictionary DesyncReporter::node_states(const PackedByteArray& state) const {
    Array body;
    if (!paths || !StateCodec::decode(state.ptr(), uint32_t(state.size()), *paths, body)) {
        return Dictionary();
    }

    return ::node_states(body);
}

void DesyncReporter::reset(bool keep_tick_log, const HashMap<uint64_t, String>* node_paths) {
    paths = node_paths;
    snapshots.clear();
    tick_log.assign(keep_tick_log ? TICK_LOG_LENGTH : 0, LoggedTick());
    pending.clear();
    remote_hashes.clear();
    reported = false;
}

void DesyncReporter::record_save(int tick, uint32_t checksum, const PackedByteArray& state) {
    snapshots.push_back({tick, checksum, state});
    if (snapshots.size() > SNAPSHOT_HISTORY) {
        snapshots.pop_front();
    }

    if (tick_log.empty() || tick < 0) {
        return;
    }

    Array body;
    if (!paths || !StateCodec::decode(state.ptr(), uint32_t(state.size()), *paths, body)) {
        return;
    }

    LoggedTick& logged = tick_log[tick % TICK_LOG_LENGTH];
    logged.tick = tick;
    logged.inputs = body[1];
    logged.hashes = hash_states(::node_states(body));
}

bool DesyncReporter::has_reported() const {
    return reported;
}

Dictionary DesyncReporter::compare_resimulation(Dictionary report, Node* root) {
    reported = true;

    int tick = report["tick"];
    Side resimulated = side_of("resimulated", tick, uint32_t(int64_t(report["local_checksum"])));
    Side first = side_of("first run", tick, uint32_t(int64_t(report["remote_checksum"])));
    return finish(report, resimulated, first, root);
}

Dictionary DesyncReporter::describe_hashes(int tick, uint32_t checksum) const {
    Dictionary message;
    message["type"] = "desync_hashes";
    message["tick"] = tick;
    message["hashes"] = side_of(String(), tick, checksum).hashes;
    return message;
}

void DesyncReporter::await_remote(const Dictionary& report) {
    reported = true;
    pending.push_back(
        {report, Time::get_singleton()->get_ticks_msec() + REMOTE_HASHES_TIMEOUT_MSEC});
}

void DesyncReporter::receive_remote(const Dictionary& message) {
    remote_hashes[int(message.get("tick", -1))] = message.get("hashes", Dictionary());
}

std::vector<Dictionary> DesyncReporter::take_finished(Node* root) {
    std::vector<Dictionary> finished;
    uint64_t now = Time::get_singleton()->get_ticks_msec();

    std::erase_if(pending, [&](const PendingReport& waiting) {
        int tick = waiting.report["tick"];
        auto remote = remote_hashes.find(tick);
        bool arrived = remote != remote_hashes.end();

        if (!arrived && now < waiting.deadline) {
            return false;
        }

        Side here = side_of("here", tick, uint32_t(int64_t(waiting.report["local_checksum"])));
        Side there{"there", Dictionary(), arrived ? remote->second : Dictionary()};
        Dictionary report = waiting.report.duplicate();
        report["remote_hashes_received"] = arrived;
        finished.push_back(finish(report, here, there, root));
        return true;
    });

    return finished;
}

const DesyncReporter::Snapshot* DesyncReporter::find(int tick, uint32_t checksum) const {
    for (auto snapshot = snapshots.rbegin(); snapshot != snapshots.rend(); ++snapshot) {
        if (snapshot->tick == tick && snapshot->checksum == checksum) {
            return &*snapshot;
        }
    }

    return nullptr;
}

DesyncReporter::Side
DesyncReporter::side_of(const String& label, int tick, uint32_t checksum) const {
    Side side{label};

    if (const Snapshot* snapshot = find(tick, checksum)) {
        side.states = node_states(snapshot->state);
        side.hashes = hash_states(side.states);
    }

    return side;
}

Dictionary
DesyncReporter::finish(Dictionary report, const Side& here, const Side& there, Node* root) {
    int tick = report["tick"];

    bool comparable = !here.hashes.is_empty() && !there.hashes.is_empty();

    Dictionary all_paths = here.hashes.duplicate();
    all_paths.merge(there.hashes);
    Array paths = comparable ? all_paths.keys() : Array();

    Array nodes;
    String details;

    for (int i = 0; i < paths.size(); i++) {
        String path = paths[i];
        if (here.hashes.get(path, Variant()) == there.hashes.get(path, Variant())) {
            continue;
        }

        GekkoSync* sync = Object::cast_to<GekkoSync>(root->get_node_or_null(NodePath(path)));
        String node_path = entity_path(root, sync, path);
        PackedStringArray properties;

        details += "\n" + node_path + "\n";

        if (here.states.has(path) && there.states.has(path) && !sync) {
            details += describe_difference(
                "state", here.states[path], there.states[path], here.label, there.label);
        } else if (here.states.has(path) && there.states.has(path)) {
            details += compare_states(
                sync, here.states[path], there.states[path], here.label, there.label, properties);
        } else if (!there.hashes.has(path)) {
            details += vformat("    only synced %s\n", here.label);
        } else if (!here.hashes.has(path)) {
            details += vformat("    only synced %s\n", there.label);
        } else if (here.states.has(path) && !sync) {
            details += vformat("    state %s: %s\n", here.label, here.states[path]);
        } else if (here.states.has(path)) {
            details += describe_state(sync, here.states[path], here.label);
        }

        Dictionary node;
        node["path"] = node_path;
        node["properties"] = properties;
        nodes.push_back(node);
    }

    String text = vformat("Desync at tick %d with player %d\n", tick, report["handle"]);
    text += vformat("Checksum %x %s, %x %s\n",
                    report["local_checksum"],
                    here.label,
                    report["remote_checksum"],
                    there.label);

    if (!comparable) {
        text +=
            vformat("No per node hashes %s, the state of tick %d was not kept or not received.\n",
                    here.hashes.is_empty() ? here.label : there.label,
                    tick);
    } else if (nodes.is_empty()) {
        text += "Every synced node matches, so the inputs or the random state differ.\n";
    } else {
        text += vformat("%d synced nodes differ:\n", nodes.size());
    }

    text += details;
    text += describe_tick_log(tick);

    report["nodes"] = nodes;
    report["file"] = write_report(tick, text);
    return report;
}

String DesyncReporter::describe_tick_log(int up_to_tick) const {
    if (tick_log.empty()) {
        return String();
    }

    std::vector<const LoggedTick*> logged;
    for (const LoggedTick& entry : tick_log) {
        if (entry.tick >= 0 && entry.tick <= up_to_tick) {
            logged.push_back(&entry);
        }
    }

    std::sort(logged.begin(), logged.end(), [](const LoggedTick* a, const LoggedTick* b) {
        return a->tick < b->tick;
    });

    String text = "\nTick log\n";
    for (const LoggedTick* entry : logged) {
        PackedStringArray inputs;
        for (int i = 0; i < entry->inputs.size(); i++) {
            inputs.push_back(PackedByteArray(entry->inputs[i]).hex_encode());
        }

        PackedStringArray hashes;
        Array paths = entry->hashes.keys();
        for (int i = 0; i < paths.size(); i++) {
            hashes.push_back(vformat("%s=%x", paths[i], entry->hashes[paths[i]]));
        }

        text += vformat("%d inputs %s hashes %s\n",
                        entry->tick,
                        String(" ").join(inputs),
                        String(" ").join(hashes));
    }

    return text;
}
