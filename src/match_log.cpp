#include "match_log.h"

#include <algorithm>
#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <vector>

using namespace godot;

static const char* LOG_DIRECTORY = "user://gekko/logs";
static const int KEPT_MATCHES = 20;
static const int LOG_VERSION = 1;

static PackedStringArray files_in(const String& directory) {
    Ref<DirAccess> dir = DirAccess::open(directory);
    return dir.is_valid() ? dir->get_files() : PackedStringArray();
}

MatchLog::~MatchLog() {
    close();
}

void MatchLog::open(const String& match_id, const String& peer_label, const Dictionary& header) {
    close();
    remove_old_matches();

    String directory = String(LOG_DIRECTORY).path_join(match_id);
    DirAccess::make_dir_recursive_absolute(directory);

    String path = directory.path_join(peer_label + String(".gklog"));
    file = FileAccess::open(path, FileAccess::WRITE);
    if (file.is_null()) {
        UtilityFunctions::push_warning(vformat("Could not write the match log %s.", path));
        return;
    }

    Dictionary first = header.duplicate();
    first["version"] = LOG_VERSION;
    first["match"] = match_id;
    first["peer"] = peer_label;
    file->store_var(first);
}

void MatchLog::close() {
    if (file.is_null()) {
        return;
    }

    for (auto& [tick, entry] : unconfirmed) {
        entry["confirmed"] = false;
        write(entry);
    }

    unconfirmed.clear();
    file->close();
    file.unref();
}

bool MatchLog::is_open() const {
    return file.is_valid();
}

void MatchLog::record_tick(int tick, Dictionary entry) {
    if (file.is_null()) {
        return;
    }

    auto previous = unconfirmed.find(tick);
    int saves = previous == unconfirmed.end() ? 1 : int(previous->second["saves"]) + 1;

    entry["tick"] = tick;
    entry["saves"] = saves;
    unconfirmed[tick] = entry;
}

void MatchLog::record_event(int tick, const String& event, const String& text) {
    if (file.is_null()) {
        return;
    }

    Dictionary record;
    record["tick"] = tick;
    record["event"] = event;
    record["text"] = text;
    write(record);
}

void MatchLog::confirm_through(int tick) {
    while (!unconfirmed.empty() && unconfirmed.begin()->first <= tick) {
        write(unconfirmed.begin()->second);
        unconfirmed.erase(unconfirmed.begin());
    }
}

void MatchLog::write(const Dictionary& record) {
    file->store_var(record);
}

void MatchLog::remove_old_matches() {
    Ref<DirAccess> logs = DirAccess::open(LOG_DIRECTORY);
    if (logs.is_null()) {
        return;
    }

    std::vector<std::pair<uint64_t, String>> matches;
    for (const String& match : logs->get_directories()) {
        String directory = String(LOG_DIRECTORY).path_join(match);
        uint64_t newest = 0;
        for (const String& log : files_in(directory)) {
            newest = std::max(newest, FileAccess::get_modified_time(directory.path_join(log)));
        }
        matches.push_back({newest, directory});
    }

    std::sort(matches.begin(), matches.end());
    for (int i = 0; i + KEPT_MATCHES < int(matches.size()); i++) {
        for (const String& log : files_in(matches[i].second)) {
            DirAccess::remove_absolute(matches[i].second.path_join(log));
        }
        DirAccess::remove_absolute(matches[i].second);
    }
}
