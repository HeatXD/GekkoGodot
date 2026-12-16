#include "register_types.h"

#include "gekko.h"
#include "gekko_animation_player.h"
#include "gekko_body_2d.h"
#include "gekko_body_3d.h"
#include "gekko_editor_plugin.h"
#include "gekko_fx.h"
#include "gekko_input.h"
#include "gekko_input_schema.h"
#include "gekko_log.h"
#include "gekko_overlay.h"
#include "gekko_peer_transport.h"
#include "gekko_physics_world.h"
#include "gekko_session.h"
#include "gekko_settings.h"
#include "gekko_shape.h"
#include "gekko_smoothing.h"
#include "gekko_spawner.h"
#include "gekko_state_node.h"
#include "gekko_sync.h"
#include "gekko_timer.h"
#include "gekko_transport.h"

#include <gdextension_interface.h>
#include <godot_cpp/classes/editor_plugin_registration.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/godot.hpp>

using namespace godot;

static Gekko* gekko = nullptr;

void initialize_gekkonet_module(ModuleInitializationLevel level) {
    if (level == MODULE_INITIALIZATION_LEVEL_EDITOR) {
        GDREGISTER_INTERNAL_CLASS(GekkoColliderGizmo3D);
        GDREGISTER_INTERNAL_CLASS(GekkoEditorPlugin);
        EditorPlugins::add_by_type<GekkoEditorPlugin>();
        return;
    }
    if (level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }

    GDREGISTER_CLASS(Gekko);
    GDREGISTER_CLASS(GekkoTransport);
    GDREGISTER_CLASS(GekkoPeerTransport);
    GDREGISTER_CLASS(GekkoInputSchema);
    GDREGISTER_CLASS(GekkoInput);
    GDREGISTER_CLASS(GekkoSync);
    GDREGISTER_ABSTRACT_CLASS(GekkoStateNode);
    GDREGISTER_CLASS(GekkoTimer);
    GDREGISTER_CLASS(GekkoSpawner);
    GDREGISTER_CLASS(GekkoSmoothing);
    GDREGISTER_CLASS(GekkoAnimationPlayer);
    GDREGISTER_CLASS(GekkoSession);
    GDREGISTER_ABSTRACT_CLASS(GekkoFx);
    GDREGISTER_ABSTRACT_CLASS(GekkoShape);
    GDREGISTER_ABSTRACT_CLASS(GekkoShape2D);
    GDREGISTER_CLASS(GekkoCircleShape2D);
    GDREGISTER_CLASS(GekkoRectShape2D);
    GDREGISTER_CLASS(GekkoCapsuleShape2D);
    GDREGISTER_ABSTRACT_CLASS(GekkoShape3D);
    GDREGISTER_CLASS(GekkoSphereShape3D);
    GDREGISTER_CLASS(GekkoBoxShape3D);
    GDREGISTER_CLASS(GekkoCapsuleShape3D);
    GDREGISTER_ABSTRACT_CLASS(GekkoPhysicsWorld);
    GDREGISTER_CLASS(GekkoPhysicsWorld2D);
    GDREGISTER_CLASS(GekkoPhysicsWorld3D);
    GDREGISTER_CLASS(GekkoBody2D);
    GDREGISTER_CLASS(GekkoCharacter2D);
    GDREGISTER_CLASS(GekkoArea2D);
    GDREGISTER_CLASS(GekkoCollider2D);
    GDREGISTER_CLASS(GekkoColliderGroup2D);
    GDREGISTER_CLASS(GekkoBody3D);
    GDREGISTER_CLASS(GekkoCharacter3D);
    GDREGISTER_CLASS(GekkoArea3D);
    GDREGISTER_CLASS(GekkoCollider3D);
    GDREGISTER_CLASS(GekkoColliderGroup3D);
    GDREGISTER_INTERNAL_CLASS(GekkoOverlay);

    GekkoSettings::register_defaults();
    GekkoLog::install();

    gekko = memnew(Gekko);
    Engine::get_singleton()->register_singleton("Gekko", gekko);
}

void uninitialize_gekkonet_module(ModuleInitializationLevel level) {
    if (level == MODULE_INITIALIZATION_LEVEL_EDITOR) {
        EditorPlugins::remove_by_type<GekkoEditorPlugin>();
        return;
    }
    if (level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }

    GekkoLog::uninstall();

    Engine::get_singleton()->unregister_singleton("Gekko");
    memdelete(gekko);
    gekko = nullptr;
}

extern "C" {

GDExtensionBool GDE_EXPORT
gekkonet_library_init(GDExtensionInterfaceGetProcAddress get_proc_address,
                      GDExtensionClassLibraryPtr library,
                      GDExtensionInitialization* initialization) {
    GDExtensionBinding::InitObject init(get_proc_address, library, initialization);

    init.register_initializer(initialize_gekkonet_module);
    init.register_terminator(uninitialize_gekkonet_module);
    init.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);

    return init.init();
}
}
