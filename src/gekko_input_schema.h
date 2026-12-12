#pragma once

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/core/gdvirtual.gen.inc>
#include <godot_cpp/variant/typed_array.hpp>
#include <vector>

namespace godot {

class GekkoInputSchema : public Resource {
    GDCLASS(GekkoInputSchema, Resource)

  public:
    void set_buttons(const TypedArray<StringName>& value);
    TypedArray<StringName> get_buttons() const;

    void set_axes(const TypedArray<Dictionary>& value);
    TypedArray<Dictionary> get_axes() const;

    int get_input_size() const;

    PackedByteArray sample(int local_index, const String& prefix) const;
    PackedByteArray pack(const Dictionary& values) const;

    bool read_button(const PackedByteArray& input, const StringName& action) const;
    int read_axis(const PackedByteArray& input, const StringName& name) const;

  protected:
    static void _bind_methods();

    GDVIRTUAL2RC(Dictionary, _sample, int, String)

  private:
    struct Field {
        StringName name;
        StringName negative;
        StringName positive;
        int offset;
        int bits;
        bool axis;
    };

    void rebuild_fields();
    const Field* find_field(const StringName& name) const;
    Dictionary sample_input_map(const String& prefix) const;

    TypedArray<StringName> buttons;
    TypedArray<Dictionary> axes;
    std::vector<Field> fields;
    int total_bits = 0;
};

} // namespace godot
