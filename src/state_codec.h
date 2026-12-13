#pragma once

#include <cstdint>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <vector>

namespace godot {

class StateWriter {
  public:
    void clear();
    size_t size() const;
    const uint8_t* data() const;

    void write_u8(uint8_t value);
    void write_u16(uint16_t value);
    void write_u32(uint32_t value);
    void write_u64(uint64_t value);
    void write_bytes(const uint8_t* bytes, size_t length);
    void write_blob(const PackedByteArray& bytes);
    void write_variant(const Variant& value);

    size_t reserve_u32();
    void patch_u32(size_t offset, uint32_t value);

  private:
    std::vector<uint8_t> buffer;
};

class StateReader {
  public:
    StateReader(const uint8_t* data, size_t length);

    bool ok() const;
    bool at_end() const;

    uint8_t read_u8();
    uint16_t read_u16();
    uint32_t read_u32();
    uint64_t read_u64();
    const uint8_t* read_bytes(size_t length);
    PackedByteArray read_blob();
    Variant read_variant();

  private:
    const uint8_t* cursor;
    const uint8_t* end;
    bool failed = false;
};

class StateCodec {
  public:
    static const uint16_t VERSION = 2;
    static const size_t HEADER_SIZE = 16;

    static void begin(StateWriter& writer, int32_t tick);
    static void finish(StateWriter& writer);
    static bool
    body_of(const uint8_t* data, uint32_t length, const uint8_t*& body, uint32_t& body_length);

    static uint32_t checksum(const uint8_t* data, size_t length);
    static uint32_t hash(const Variant& value);
    static uint64_t node_id(const String& path);

    static Array decode_node(const uint8_t* data, size_t length);
    static bool decode(const uint8_t* data,
                       uint32_t length,
                       const HashMap<uint64_t, String>& paths,
                       Array& body);
};

} // namespace godot
