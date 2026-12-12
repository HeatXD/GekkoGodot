#pragma once

#include <godot_cpp/classes/file_access.hpp>
#include <map>

namespace godot {

class MatchLog {
  public:
    ~MatchLog();

    void open(const String& match_id, const String& peer_label, const Dictionary& header);
    void close();
    bool is_open() const;

    void record_tick(int tick, Dictionary entry);
    void record_event(int tick, const String& event, const String& text);
    void confirm_through(int tick);

  private:
    void write(const Dictionary& record);
    static void remove_old_matches();

    Ref<FileAccess> file;
    std::map<int, Dictionary> unconfirmed;
};

} // namespace godot
