#pragma once

#include "gekko_fx.h"

#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/classes/shape3d.hpp>

namespace godot {

Color collision_color(bool disabled);

class GekkoShape : public Resource {
    GDCLASS(GekkoShape, Resource)

  public:
    virtual GekkoPhysics::ShapeDef shape_def() const;

  protected:
    static void _bind_methods();
};

class GekkoShape2D : public GekkoShape {
    GDCLASS(GekkoShape2D, GekkoShape)

  public:
    virtual void draw(CanvasItem* canvas, const Color& color) const;

  protected:
    static void _bind_methods();
};

class GekkoCircleShape2D : public GekkoShape2D {
    GDCLASS(GekkoCircleShape2D, GekkoShape2D)

  public:
    void set_radius(double value);
    double get_radius() const;

    GekkoPhysics::ShapeDef shape_def() const override;
    void draw(CanvasItem* canvas, const Color& color) const override;

  protected:
    static void _bind_methods();

  private:
    double radius = 16.0;
};

class GekkoRectShape2D : public GekkoShape2D {
    GDCLASS(GekkoRectShape2D, GekkoShape2D)

  public:
    void set_size(const Vector2& value);
    Vector2 get_size() const;

    GekkoPhysics::ShapeDef shape_def() const override;
    void draw(CanvasItem* canvas, const Color& color) const override;

  protected:
    static void _bind_methods();

  private:
    Vector2 size = Vector2(32.0, 32.0);
};

class GekkoCapsuleShape2D : public GekkoShape2D {
    GDCLASS(GekkoCapsuleShape2D, GekkoShape2D)

  public:
    void set_radius(double value);
    double get_radius() const;
    void set_height(double value);
    double get_height() const;

    GekkoPhysics::ShapeDef shape_def() const override;
    void draw(CanvasItem* canvas, const Color& color) const override;

  protected:
    static void _bind_methods();

  private:
    double radius = 16.0;
    double height = 64.0;
};

class GekkoShape3D : public GekkoShape {
    GDCLASS(GekkoShape3D, GekkoShape)

  public:
    virtual Ref<Shape3D> debug_shape() const;

  protected:
    static void _bind_methods();
};

class GekkoSphereShape3D : public GekkoShape3D {
    GDCLASS(GekkoSphereShape3D, GekkoShape3D)

  public:
    void set_radius(double value);
    double get_radius() const;

    GekkoPhysics::ShapeDef shape_def() const override;
    Ref<Shape3D> debug_shape() const override;

  protected:
    static void _bind_methods();

  private:
    double radius = 0.5;
};

class GekkoBoxShape3D : public GekkoShape3D {
    GDCLASS(GekkoBoxShape3D, GekkoShape3D)

  public:
    void set_size(const Vector3& value);
    Vector3 get_size() const;

    GekkoPhysics::ShapeDef shape_def() const override;
    Ref<Shape3D> debug_shape() const override;

  protected:
    static void _bind_methods();

  private:
    Vector3 size = Vector3(1.0, 1.0, 1.0);
};

class GekkoCapsuleShape3D : public GekkoShape3D {
    GDCLASS(GekkoCapsuleShape3D, GekkoShape3D)

  public:
    void set_radius(double value);
    double get_radius() const;
    void set_height(double value);
    double get_height() const;

    GekkoPhysics::ShapeDef shape_def() const override;
    Ref<Shape3D> debug_shape() const override;

  protected:
    static void _bind_methods();

  private:
    double radius = 0.5;
    double height = 2.0;
};

} // namespace godot
