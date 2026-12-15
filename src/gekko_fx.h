#pragma once

#include <gekkophysics.h>
#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector2i.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector3i.hpp>

namespace godot {

using GekkoPhysics::Unit;
using GekkoPhysics::Vec3;

constexpr int64_t FX_ONE = 1024;
constexpr int FX_SHIFT = 6;

inline Unit fx_unit(int64_t value) {
    return Unit::from_raw_value(value * (int64_t(1) << FX_SHIFT));
}

inline int64_t fx_value(Unit value) {
    return (value.raw_value() + (int64_t(1) << (FX_SHIFT - 1))) >> FX_SHIFT;
}

inline Vec3 fx_vec3(const Vector2i& value) {
    return Vec3(fx_unit(value.x), fx_unit(value.y), Unit{0});
}

inline Vec3 fx_vec3(const Vector3i& value) {
    return Vec3(fx_unit(value.x), fx_unit(value.y), fx_unit(value.z));
}

inline Vector2i fx_vector2i(const Vec3& value) {
    return Vector2i(int32_t(fx_value(value.x)), int32_t(fx_value(value.y)));
}

inline Vector3i fx_vector3i(const Vec3& value) {
    return Vector3i(
        int32_t(fx_value(value.x)), int32_t(fx_value(value.y)), int32_t(fx_value(value.z)));
}

Unit authored_unit(double value);
Vec3 authored_vec3(const Vector2& value);
Vec3 authored_vec3(const Vector3& value);
int authored_degrees(double value);

class GekkoFx : public Object {
    GDCLASS(GekkoFx, Object)

  public:
    static constexpr int64_t ONE = FX_ONE;

    static int64_t ratio(int64_t num, int64_t den);
    static int64_t parse(const String& text);
    static int64_t mul(int64_t a, int64_t b);
    static int64_t div(int64_t a, int64_t b);
    static int64_t sqrt(int64_t value);
    static int64_t sin(int64_t degrees);
    static int64_t cos(int64_t degrees);
    static int64_t length(const Variant& vector);
    static Variant normalized(const Variant& vector);
    static double to_float(int64_t value);
    static Variant to_vector(const Variant& vector);

  protected:
    static void _bind_methods();
};

} // namespace godot
