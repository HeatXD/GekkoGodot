#include "gekko_fx.h"

#include <algorithm>
#include <cmath>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;

static const double AUTHORED_LIMIT = double(int64_t(1) << 40);
static const int64_t FULL_TURN = 360 * FX_ONE;

Unit godot::authored_unit(double value) {
    double scaled = std::clamp(value, -AUTHORED_LIMIT, AUTHORED_LIMIT) * 65536.0;
    return Unit::from_raw_value(int64_t(std::llround(scaled)));
}

Vec3 godot::authored_vec3(const Vector2& value) {
    return Vec3(authored_unit(value.x), authored_unit(value.y), Unit{0});
}

Vec3 godot::authored_vec3(const Vector3& value) {
    return Vec3(authored_unit(value.x), authored_unit(value.y), authored_unit(value.z));
}

int godot::authored_degrees(double value) {
    return int(std::llround(std::fmod(value, 360.0)));
}

int64_t GekkoFx::ratio(int64_t num, int64_t den) {
    return fx_value(GekkoPhysics::Ratio(num, den));
}

int64_t GekkoFx::parse(const String& text) {
    CharString chars = text.strip_edges().utf8();
    std::optional<Unit> value = GekkoPhysics::ParseUnit(std::string_view(chars.get_data()));
    if (!value) {
        UtilityFunctions::push_error(
            vformat("GekkoFx.parse: \"%s\" is not a plain decimal.", text));
        return 0;
    }
    return fx_value(*value);
}

int64_t GekkoFx::mul(int64_t a, int64_t b) {
    return fx_value(fx_unit(a) * fx_unit(b));
}

int64_t GekkoFx::div(int64_t a, int64_t b) {
    if (b == 0) {
        UtilityFunctions::push_error("GekkoFx.div: division by zero.");
        return 0;
    }
    return fx_value(fx_unit(a) / fx_unit(b));
}

int64_t GekkoFx::sqrt(int64_t value) {
    return value <= 0 ? 0 : fx_value(GekkoPhysics::sqrt(fx_unit(value)));
}

static Unit turn_sin(int64_t degrees) {
    degrees %= FULL_TURN;
    if (degrees % FX_ONE == 0) {
        return GekkoPhysics::sindeg(int(degrees / FX_ONE));
    }
    return fpm::sin(Unit::pi() * fx_unit(degrees) / Unit{180});
}

int64_t GekkoFx::sin(int64_t degrees) {
    return fx_value(turn_sin(degrees));
}

int64_t GekkoFx::cos(int64_t degrees) {
    return fx_value(turn_sin(degrees % FULL_TURN + 90 * FX_ONE));
}

static Vec3 vector_vec3(const Variant& vector) {
    if (vector.get_type() == Variant::VECTOR2I) {
        return fx_vec3(Vector2i(vector));
    }
    if (vector.get_type() == Variant::VECTOR3I) {
        return fx_vec3(Vector3i(vector));
    }
    UtilityFunctions::push_error("GekkoFx expects a Vector2i or a Vector3i.");
    return Vec3();
}

static Variant shaped_like(const Variant& vector, const Vec3& value) {
    if (vector.get_type() == Variant::VECTOR3I) {
        return fx_vector3i(value);
    }
    return fx_vector2i(value);
}

int64_t GekkoFx::length(const Variant& vector) {
    return fx_value(GekkoPhysics::length(vector_vec3(vector)));
}

Variant GekkoFx::normalized(const Variant& vector) {
    return shaped_like(vector, GekkoPhysics::normalize(vector_vec3(vector)));
}

double GekkoFx::to_float(int64_t value) {
    return double(value) / double(FX_ONE);
}

Variant GekkoFx::to_vector(const Variant& vector) {
    if (vector.get_type() == Variant::VECTOR3I) {
        return Vector3(Vector3i(vector)) / double(FX_ONE);
    }
    return Vector2(Vector2i(vector)) / double(FX_ONE);
}

void GekkoFx::_bind_methods() {
    ClassDB::bind_static_method("GekkoFx", D_METHOD("ratio", "num", "den"), &GekkoFx::ratio);
    ClassDB::bind_static_method("GekkoFx", D_METHOD("parse", "text"), &GekkoFx::parse);
    ClassDB::bind_static_method("GekkoFx", D_METHOD("mul", "a", "b"), &GekkoFx::mul);
    ClassDB::bind_static_method("GekkoFx", D_METHOD("div", "a", "b"), &GekkoFx::div);
    ClassDB::bind_static_method("GekkoFx", D_METHOD("sqrt", "value"), &GekkoFx::sqrt);
    ClassDB::bind_static_method("GekkoFx", D_METHOD("sin", "degrees"), &GekkoFx::sin);
    ClassDB::bind_static_method("GekkoFx", D_METHOD("cos", "degrees"), &GekkoFx::cos);
    ClassDB::bind_static_method("GekkoFx", D_METHOD("length", "vector"), &GekkoFx::length);
    ClassDB::bind_static_method("GekkoFx", D_METHOD("normalized", "vector"), &GekkoFx::normalized);
    ClassDB::bind_static_method("GekkoFx", D_METHOD("to_float", "value"), &GekkoFx::to_float);
    ClassDB::bind_static_method("GekkoFx", D_METHOD("to_vector", "vector"), &GekkoFx::to_vector);

    BIND_CONSTANT(ONE);
}
