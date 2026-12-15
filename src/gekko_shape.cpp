#include "gekko_shape.h"

#include <algorithm>
#include <cmath>
#include <godot_cpp/classes/box_shape3d.hpp>
#include <godot_cpp/classes/capsule_shape3d.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/sphere_shape3d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <numbers>

using namespace godot;
using GekkoPhysics::ShapeDef;

static const int ARC_POINTS = 12;

Color godot::collision_color(bool disabled) {
    Color color = ProjectSettings::get_singleton()->get_setting(
        "debug/shapes/collision/shape_color", Color(0.0, 0.6, 0.7, 0.42));
    if (!disabled) {
        return color;
    }

    float value = color.get_v();
    return Color(value, value, value, color.a * 0.5f);
}

static Unit larger(Unit a, Unit b) {
    return a > b ? a : b;
}

static void add_arc(PackedVector2Array& points, const Vector2& center, double radius, double from) {
    for (int i = 0; i <= ARC_POINTS; i++) {
        double angle = from + std::numbers::pi * i / ARC_POINTS;
        points.push_back(center + Vector2(std::cos(angle), std::sin(angle)) * radius);
    }
}

ShapeDef GekkoShape::shape_def() const {
    return ShapeDef();
}

void GekkoShape::_bind_methods() {}

void GekkoShape2D::draw(CanvasItem* canvas, const Color& color) const {}

void GekkoShape2D::_bind_methods() {}

void GekkoCircleShape2D::set_radius(double value) {
    radius = std::max(value, 0.01);
    emit_changed();
}

double GekkoCircleShape2D::get_radius() const {
    return radius;
}

ShapeDef GekkoCircleShape2D::shape_def() const {
    return ShapeDef::Sphere(authored_unit(radius));
}

void GekkoCircleShape2D::draw(CanvasItem* canvas, const Color& color) const {
    canvas->draw_circle(Vector2(), radius, color);
}

void GekkoCircleShape2D::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_radius", "radius"), &GekkoCircleShape2D::set_radius);
    ClassDB::bind_method(D_METHOD("get_radius"), &GekkoCircleShape2D::get_radius);
    ADD_PROPERTY(
        PropertyInfo(Variant::FLOAT, "radius", PROPERTY_HINT_RANGE, "0.01,512,0.01,suffix:px"),
        "set_radius",
        "get_radius");
}

void GekkoRectShape2D::set_size(const Vector2& value) {
    size = value.max(Vector2(0.01, 0.01));
    emit_changed();
}

Vector2 GekkoRectShape2D::get_size() const {
    return size;
}

ShapeDef GekkoRectShape2D::shape_def() const {
    Vec3 half = authored_vec3(size / 2.0);
    half.z = larger(half.x, half.y);
    return ShapeDef::Box(half);
}

void GekkoRectShape2D::draw(CanvasItem* canvas, const Color& color) const {
    canvas->draw_rect(Rect2(-size / 2.0, size), color);
}

void GekkoRectShape2D::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_size", "size"), &GekkoRectShape2D::set_size);
    ClassDB::bind_method(D_METHOD("get_size"), &GekkoRectShape2D::get_size);
    ADD_PROPERTY(PropertyInfo(Variant::VECTOR2, "size", PROPERTY_HINT_NONE, "suffix:px"),
                 "set_size",
                 "get_size");
}

void GekkoCapsuleShape2D::set_radius(double value) {
    radius = std::max(value, 0.01);
    emit_changed();
}

double GekkoCapsuleShape2D::get_radius() const {
    return radius;
}

void GekkoCapsuleShape2D::set_height(double value) {
    height = std::max(value, 0.02);
    emit_changed();
}

double GekkoCapsuleShape2D::get_height() const {
    return height;
}

ShapeDef GekkoCapsuleShape2D::shape_def() const {
    return ShapeDef::Capsule(authored_unit(radius), authored_unit(std::max(height, radius * 2.0)));
}

void GekkoCapsuleShape2D::draw(CanvasItem* canvas, const Color& color) const {
    double middle = std::max(height / 2.0 - radius, 0.0);
    PackedVector2Array points;
    add_arc(points, Vector2(0.0, middle), radius, 0.0);
    add_arc(points, Vector2(0.0, -middle), radius, std::numbers::pi);
    canvas->draw_colored_polygon(points, color);
}

void GekkoCapsuleShape2D::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_radius", "radius"), &GekkoCapsuleShape2D::set_radius);
    ClassDB::bind_method(D_METHOD("get_radius"), &GekkoCapsuleShape2D::get_radius);
    ClassDB::bind_method(D_METHOD("set_height", "height"), &GekkoCapsuleShape2D::set_height);
    ClassDB::bind_method(D_METHOD("get_height"), &GekkoCapsuleShape2D::get_height);
    ADD_PROPERTY(
        PropertyInfo(Variant::FLOAT, "radius", PROPERTY_HINT_RANGE, "0.01,512,0.01,suffix:px"),
        "set_radius",
        "get_radius");
    ADD_PROPERTY(
        PropertyInfo(Variant::FLOAT, "height", PROPERTY_HINT_RANGE, "0.02,1024,0.01,suffix:px"),
        "set_height",
        "get_height");
}

Ref<Shape3D> GekkoShape3D::debug_shape() const {
    return Ref<Shape3D>();
}

void GekkoShape3D::_bind_methods() {}

void GekkoSphereShape3D::set_radius(double value) {
    radius = std::max(value, 0.01);
    emit_changed();
}

double GekkoSphereShape3D::get_radius() const {
    return radius;
}

ShapeDef GekkoSphereShape3D::shape_def() const {
    return ShapeDef::Sphere(authored_unit(radius));
}

Ref<Shape3D> GekkoSphereShape3D::debug_shape() const {
    Ref<SphereShape3D> debug;
    debug.instantiate();
    debug->set_radius(radius);
    return debug;
}

void GekkoSphereShape3D::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_radius", "radius"), &GekkoSphereShape3D::set_radius);
    ClassDB::bind_method(D_METHOD("get_radius"), &GekkoSphereShape3D::get_radius);
    ADD_PROPERTY(
        PropertyInfo(Variant::FLOAT, "radius", PROPERTY_HINT_RANGE, "0.01,512,0.01,suffix:m"),
        "set_radius",
        "get_radius");
}

void GekkoBoxShape3D::set_size(const Vector3& value) {
    size = value.max(Vector3(0.01, 0.01, 0.01));
    emit_changed();
}

Vector3 GekkoBoxShape3D::get_size() const {
    return size;
}

ShapeDef GekkoBoxShape3D::shape_def() const {
    return ShapeDef::Box(authored_vec3(size / 2.0));
}

Ref<Shape3D> GekkoBoxShape3D::debug_shape() const {
    Ref<BoxShape3D> debug;
    debug.instantiate();
    debug->set_size(size);
    return debug;
}

void GekkoBoxShape3D::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_size", "size"), &GekkoBoxShape3D::set_size);
    ClassDB::bind_method(D_METHOD("get_size"), &GekkoBoxShape3D::get_size);
    ADD_PROPERTY(PropertyInfo(Variant::VECTOR3, "size", PROPERTY_HINT_NONE, "suffix:m"),
                 "set_size",
                 "get_size");
}

void GekkoCapsuleShape3D::set_radius(double value) {
    radius = std::max(value, 0.01);
    emit_changed();
}

double GekkoCapsuleShape3D::get_radius() const {
    return radius;
}

void GekkoCapsuleShape3D::set_height(double value) {
    height = std::max(value, 0.02);
    emit_changed();
}

double GekkoCapsuleShape3D::get_height() const {
    return height;
}

ShapeDef GekkoCapsuleShape3D::shape_def() const {
    return ShapeDef::Capsule(authored_unit(radius), authored_unit(std::max(height, radius * 2.0)));
}

Ref<Shape3D> GekkoCapsuleShape3D::debug_shape() const {
    Ref<CapsuleShape3D> debug;
    debug.instantiate();
    debug->set_radius(radius);
    debug->set_height(std::max(height, radius * 2.0));
    return debug;
}

void GekkoCapsuleShape3D::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_radius", "radius"), &GekkoCapsuleShape3D::set_radius);
    ClassDB::bind_method(D_METHOD("get_radius"), &GekkoCapsuleShape3D::get_radius);
    ClassDB::bind_method(D_METHOD("set_height", "height"), &GekkoCapsuleShape3D::set_height);
    ClassDB::bind_method(D_METHOD("get_height"), &GekkoCapsuleShape3D::get_height);
    ADD_PROPERTY(
        PropertyInfo(Variant::FLOAT, "radius", PROPERTY_HINT_RANGE, "0.01,512,0.01,suffix:m"),
        "set_radius",
        "get_radius");
    ADD_PROPERTY(
        PropertyInfo(Variant::FLOAT, "height", PROPERTY_HINT_RANGE, "0.02,1024,0.01,suffix:m"),
        "set_height",
        "get_height");
}
