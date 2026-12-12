#pragma once

#include <cstdint>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>

namespace godot {

class StateCodec {
  public:
    static PackedByteArray encode(int32_t tick, const Array& body);
    static bool decode(const uint8_t* data, uint32_t length, Array& body);
    static uint32_t checksum(const PackedByteArray& encoded);
    static uint32_t hash(const Variant& value);
};

} // namespace godot
