#pragma once

#include "gekko_input_schema.h"

#include <godot_cpp/classes/ref_counted.hpp>

namespace godot {

class GekkoInput : public RefCounted {
    GDCLASS(GekkoInput, RefCounted)

  public:
    static Ref<GekkoInput> create(const Ref<GekkoInputSchema>& schema,
                                  int handle,
                                  const PackedByteArray& current,
                                  const PackedByteArray& previous);

    bool is_pressed(const StringName& action) const;
    bool is_just_pressed(const StringName& action) const;
    bool is_just_released(const StringName& action) const;
    int get_axis(const StringName& name) const;
    int get_handle() const;
    PackedByteArray get_bytes() const;

  protected:
    static void _bind_methods();

  private:
    bool was_pressed(const StringName& action) const;

    Ref<GekkoInputSchema> schema;
    int handle = -1;
    PackedByteArray current;
    PackedByteArray previous;
};

} // namespace godot
