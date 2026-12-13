#include "state_codec.h"

#include <cstddef>
#include <cstring>
#include <godot_cpp/variant/utility_functions.hpp>

#define XXH_INLINE_ALL
#include <xxhash.h>

using namespace godot;

static const uint32_t MAGIC = 0x54534b47;

struct StateHeader {
    uint32_t magic;
    uint16_t version;
    uint16_t flags;
    int32_t tick;
    uint32_t body_length;
};

static_assert(sizeof(StateHeader) == StateCodec::HEADER_SIZE);

template <typename T> static T read_raw(const uint8_t* bytes) {
    T value;
    std::memcpy(&value, bytes, sizeof(T));
    return value;
}

void StateWriter::clear() {
    buffer.clear();
}

size_t StateWriter::size() const {
    return buffer.size();
}

const uint8_t* StateWriter::data() const {
    return buffer.data();
}

void StateWriter::write_u8(uint8_t value) {
    buffer.push_back(value);
}

void StateWriter::write_u16(uint16_t value) {
    write_bytes(reinterpret_cast<const uint8_t*>(&value), sizeof(value));
}

void StateWriter::write_u32(uint32_t value) {
    write_bytes(reinterpret_cast<const uint8_t*>(&value), sizeof(value));
}

void StateWriter::write_u64(uint64_t value) {
    write_bytes(reinterpret_cast<const uint8_t*>(&value), sizeof(value));
}

void StateWriter::write_bytes(const uint8_t* bytes, size_t length) {
    buffer.insert(buffer.end(), bytes, bytes + length);
}

void StateWriter::write_blob(const PackedByteArray& bytes) {
    write_u32(uint32_t(bytes.size()));
    write_bytes(bytes.ptr(), bytes.size());
}

void StateWriter::write_variant(const Variant& value) {
    Variant::Type type = value.get_type();
    write_u8(uint8_t(type));

    switch (type) {
    case Variant::NIL:
        break;
    case Variant::BOOL:
        write_u8(bool(value));
        break;
    case Variant::INT:
        write_u64(uint64_t(int64_t(value)));
        break;
    case Variant::FLOAT: {
        double number = value;
        write_bytes(reinterpret_cast<const uint8_t*>(&number), sizeof(number));
        break;
    }
    case Variant::VECTOR2I: {
        Vector2i vector = value;
        write_u32(uint32_t(vector.x));
        write_u32(uint32_t(vector.y));
        break;
    }
    case Variant::VECTOR3I: {
        Vector3i vector = value;
        write_u32(uint32_t(vector.x));
        write_u32(uint32_t(vector.y));
        write_u32(uint32_t(vector.z));
        break;
    }
    default:
        write_blob(UtilityFunctions::var_to_bytes(value));
        break;
    }
}

size_t StateWriter::reserve_u32() {
    size_t offset = buffer.size();
    write_u32(0);
    return offset;
}

void StateWriter::patch_u32(size_t offset, uint32_t value) {
    std::memcpy(buffer.data() + offset, &value, sizeof(value));
}

StateReader::StateReader(const uint8_t* data, size_t length) : cursor(data), end(data + length) {}

bool StateReader::ok() const {
    return !failed;
}

bool StateReader::at_end() const {
    return failed || cursor >= end;
}

const uint8_t* StateReader::read_bytes(size_t length) {
    if (failed || size_t(end - cursor) < length) {
        failed = true;
        return nullptr;
    }

    const uint8_t* bytes = cursor;
    cursor += length;
    return bytes;
}

uint8_t StateReader::read_u8() {
    const uint8_t* bytes = read_bytes(1);
    return bytes ? *bytes : 0;
}

uint16_t StateReader::read_u16() {
    const uint8_t* bytes = read_bytes(2);
    return bytes ? read_raw<uint16_t>(bytes) : 0;
}

uint32_t StateReader::read_u32() {
    const uint8_t* bytes = read_bytes(4);
    return bytes ? read_raw<uint32_t>(bytes) : 0;
}

uint64_t StateReader::read_u64() {
    const uint8_t* bytes = read_bytes(8);
    return bytes ? read_raw<uint64_t>(bytes) : 0;
}

PackedByteArray StateReader::read_blob() {
    uint32_t length = read_u32();
    const uint8_t* bytes = read_bytes(length);

    PackedByteArray blob;
    if (bytes) {
        blob.resize(length);
        std::memcpy(blob.ptrw(), bytes, length);
    }
    return blob;
}

Variant StateReader::read_variant() {
    Variant::Type type = Variant::Type(read_u8());

    switch (type) {
    case Variant::NIL:
        return Variant();
    case Variant::BOOL:
        return read_u8() != 0;
    case Variant::INT:
        return int64_t(read_u64());
    case Variant::FLOAT: {
        const uint8_t* bytes = read_bytes(sizeof(double));
        return bytes ? read_raw<double>(bytes) : 0.0;
    }
    case Variant::VECTOR2I: {
        int32_t x = int32_t(read_u32());
        int32_t y = int32_t(read_u32());
        return Vector2i(x, y);
    }
    case Variant::VECTOR3I: {
        int32_t x = int32_t(read_u32());
        int32_t y = int32_t(read_u32());
        int32_t z = int32_t(read_u32());
        return Vector3i(x, y, z);
    }
    default:
        return UtilityFunctions::bytes_to_var(read_blob());
    }
}

void StateCodec::begin(StateWriter& writer, int32_t tick) {
    StateHeader header{MAGIC, StateCodec::VERSION, 0, tick, 0};
    writer.clear();
    writer.write_bytes(reinterpret_cast<const uint8_t*>(&header), sizeof(header));
}

void StateCodec::finish(StateWriter& writer) {
    writer.patch_u32(offsetof(StateHeader, body_length),
                     uint32_t(writer.size() - sizeof(StateHeader)));
}

bool StateCodec::body_of(const uint8_t* data,
                         uint32_t length,
                         const uint8_t*& body,
                         uint32_t& body_length) {
    if (!data || length < sizeof(StateHeader)) {
        return false;
    }

    StateHeader header = read_raw<StateHeader>(data);
    if (header.magic != MAGIC || header.version != StateCodec::VERSION ||
        sizeof(header) + header.body_length > length) {
        return false;
    }

    body = data + sizeof(header);
    body_length = header.body_length;
    return true;
}

uint32_t StateCodec::checksum(const uint8_t* data, size_t length) {
    return uint32_t(XXH3_64bits(data, length));
}

uint32_t StateCodec::hash(const Variant& value) {
    PackedByteArray bytes = UtilityFunctions::var_to_bytes(value);
    return checksum(bytes.ptr(), bytes.size());
}

uint64_t StateCodec::node_id(const String& path) {
    CharString utf8 = path.utf8();
    return XXH3_64bits(utf8.get_data(), utf8.length());
}

Array StateCodec::decode_node(const uint8_t* data, size_t length) {
    StateReader reader(data, length);

    bool active = reader.read_u8() != 0;
    uint16_t count = reader.read_u16();

    Array values;
    for (uint16_t i = 0; i < count && reader.ok(); i++) {
        values.push_back(reader.read_variant());
    }

    PackedByteArray custom_bytes = reader.read_blob();
    Dictionary custom;
    if (!custom_bytes.is_empty()) {
        custom = UtilityFunctions::bytes_to_var(custom_bytes);
    }

    Array state;
    state.push_back(active);
    state.push_back(values);
    state.push_back(custom);
    return state;
}

bool StateCodec::decode(const uint8_t* data,
                        uint32_t length,
                        const HashMap<uint64_t, String>& paths,
                        Array& body) {
    const uint8_t* bytes = nullptr;
    uint32_t body_length = 0;
    if (!body_of(data, length, bytes, body_length)) {
        return false;
    }

    StateReader reader(bytes, body_length);
    int64_t random_state = int64_t(reader.read_u64());

    Array inputs;
    uint8_t input_count = reader.read_u8();
    for (uint8_t i = 0; i < input_count; i++) {
        inputs.push_back(reader.read_blob());
    }

    Array states = UtilityFunctions::bytes_to_var(reader.read_blob());
    Array animations = UtilityFunctions::bytes_to_var(reader.read_blob());

    Array nodes;
    uint32_t node_count = reader.read_u32();
    for (uint32_t i = 0; i < node_count && reader.ok(); i++) {
        uint64_t id = reader.read_u64();
        uint32_t node_length = reader.read_u32();
        const uint8_t* node_bytes = reader.read_bytes(node_length);
        if (!node_bytes) {
            break;
        }

        const String* path = paths.getptr(id);
        Array entry;
        entry.push_back(path ? *path : vformat("#%x", int64_t(id)));
        entry.push_back(decode_node(node_bytes, node_length));
        nodes.push_back(entry);
    }

    if (!reader.ok()) {
        return false;
    }

    body.clear();
    body.push_back(random_state);
    body.push_back(inputs);
    body.push_back(nodes);
    body.push_back(states);
    body.push_back(animations);
    return true;
}
