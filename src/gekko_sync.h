#pragma once

#include "gekko_input.h"
#include "state_codec.h"

#include <godot_cpp/classes/node.hpp>
#include <map>
#include <vector>

namespace godot {

class GekkoSync : public Node {
    GDCLASS(GekkoSync, Node)

  public:
    void set_properties(const PackedStringArray& value);
    PackedStringArray get_properties() const;

    void set_player(int value);
    int get_player() const;

    void set_active(bool value);
    bool is_active() const;

    void set_ignored(const PackedStringArray& value);
    PackedStringArray get_ignored() const;

    void tick(const Ref<GekkoInput>& input);
    void write_state(StateWriter& writer, bool check_idle);
    void read_state(const uint8_t* data, size_t length);

    PackedStringArray _get_configuration_warnings() const override;

  protected:
    static void _bind_methods();
    void _notification(int what);

  private:
    struct TickRecord {
        std::vector<uint8_t> saved;
        PackedByteArray input;
        Dictionary watched;
    };

    Dictionary read_watched();
    void check_unsynced(int frame, const Ref<GekkoInput>& input, const Dictionary& before);
    void report_unsynced(const StringName& name) const;
    void encode_state(StateWriter& writer) const;
    void check_idle_state() const;
    String owner_name() const;

    PackedStringArray properties;
    std::vector<StringName> property_names;
    PackedStringArray ignored;
    int player = -1;
    bool active = true;
    std::vector<uint8_t> saved_bytes;
    bool saved_bytes_current = false;

    std::vector<StringName> watched_names;
    bool watched_names_ready = false;
    std::map<int, TickRecord> history;
    const void* history_session = nullptr;
};

} // namespace godot
