#include "state_codec.h"

#include <array>
#include <cstring>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

static const uint32_t MAGIC = 0x54534b47;
static const uint16_t VERSION = 1;

struct StateHeader {
    uint32_t magic;
    uint16_t version;
    uint16_t flags;
    int32_t tick;
    uint32_t body_length;
};

static std::array<uint32_t, 256> make_crc_table() {
    std::array<uint32_t, 256> table{};
    for (uint32_t i = 0; i < 256; i++) {
        uint32_t crc = i;
        for (int bit = 0; bit < 8; bit++) {
            crc = (crc & 1) ? (crc >> 1) ^ 0xEDB88320u : crc >> 1;
        }
        table[i] = crc;
    }
    return table;
}

static uint32_t crc32(const uint8_t* data, size_t length) {
    static const std::array<uint32_t, 256> table = make_crc_table();

    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < length; i++) {
        crc = table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
    }
    return crc ^ 0xFFFFFFFFu;
}

PackedByteArray StateCodec::encode(int32_t tick, const Array& body) {
    PackedByteArray encoded_body = UtilityFunctions::var_to_bytes(body);

    StateHeader header{MAGIC, VERSION, 0, tick, uint32_t(encoded_body.size())};

    PackedByteArray state;
    state.resize(sizeof(header) + encoded_body.size());
    std::memcpy(state.ptrw(), &header, sizeof(header));
    std::memcpy(state.ptrw() + sizeof(header), encoded_body.ptr(), encoded_body.size());
    return state;
}

bool StateCodec::decode(const uint8_t* data, uint32_t length, Array& body) {
    if (!data || length < sizeof(StateHeader)) {
        return false;
    }

    StateHeader header;
    std::memcpy(&header, data, sizeof(header));

    if (header.magic != MAGIC || header.version != VERSION) {
        return false;
    }

    if (sizeof(header) + header.body_length > length) {
        return false;
    }

    PackedByteArray encoded_body;
    encoded_body.resize(header.body_length);
    std::memcpy(encoded_body.ptrw(), data + sizeof(header), header.body_length);

    Variant decoded = UtilityFunctions::bytes_to_var(encoded_body);
    if (decoded.get_type() != Variant::ARRAY) {
        return false;
    }

    body = decoded;
    return true;
}

uint32_t StateCodec::checksum(const PackedByteArray& encoded) {
    if (encoded.size() <= int64_t(sizeof(StateHeader))) {
        return 0;
    }

    return crc32(encoded.ptr() + sizeof(StateHeader), encoded.size() - sizeof(StateHeader));
}

uint32_t StateCodec::hash(const Variant& value) {
    PackedByteArray bytes = UtilityFunctions::var_to_bytes(value);
    return crc32(bytes.ptr(), bytes.size());
}
