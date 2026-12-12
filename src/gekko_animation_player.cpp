#include "gekko_animation_player.h"

#include "gekko.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

static bool has_side_effects(Animation::TrackType type) {
    return type == Animation::TYPE_METHOD || type == Animation::TYPE_AUDIO;
}

GekkoAnimationPlayer::GekkoAnimationPlayer() {
    take_manual_control();
}

void GekkoAnimationPlayer::tick(bool resimulating) {
    if (resimulating && !muted) {
        mute_side_effects();
    } else if (!resimulating && muted) {
        unmute_side_effects();
    }

    advance(1.0 / Engine::get_singleton()->get_physics_ticks_per_second());
}

Array GekkoAnimationPlayer::save_state() {
    float speed_scale = get_speed_scale();
    set_speed_scale(1.0f);
    float custom_speed = get_playing_speed();
    set_speed_scale(speed_scale);

    Array state;
    state.push_back(get_assigned_animation());
    state.push_back(is_playing());
    state.push_back(get_assigned_animation().is_empty() ? 0.0 : get_current_animation_position());
    state.push_back(speed_scale);
    state.push_back(custom_speed);
    state.push_back(get_queue());
    return state;
}

void GekkoAnimationPlayer::load_state(const Array& state) {
    StringName animation = state[0];
    bool playing = state[1];
    double position = state[2];

    set_speed_scale(state[3]);
    clear_queue();

    if (animation.is_empty()) {
        stop();
    } else {
        play(animation, 0.0, state[4]);
        seek(position, true, true);

        if (!playing) {
            pause();
        }
    }

    TypedArray<StringName> queued = state[5];
    for (int i = 0; i < queued.size(); i++) {
        queue(queued[i]);
    }
}

void GekkoAnimationPlayer::take_manual_control() {
    set_callback_mode_process(ANIMATION_CALLBACK_MODE_PROCESS_MANUAL);
    set_callback_mode_method(ANIMATION_CALLBACK_MODE_METHOD_IMMEDIATE);
}

void GekkoAnimationPlayer::mute_side_effects() {
    for (const String& name : get_animation_list()) {
        Ref<Animation> animation = get_animation(name);

        for (int track = 0; track < animation->get_track_count(); track++) {
            if (has_side_effects(animation->track_get_type(track)) &&
                animation->track_is_enabled(track)) {
                animation->track_set_enabled(track, false);
                muted_tracks.push_back({animation, track});
            }
        }
    }

    muted = true;
}

void GekkoAnimationPlayer::unmute_side_effects() {
    for (const MutedTrack& muted_track : muted_tracks) {
        if (muted_track.track < muted_track.animation->get_track_count()) {
            muted_track.animation->track_set_enabled(muted_track.track, true);
        }
    }

    muted_tracks.clear();
    muted = false;
}

void GekkoAnimationPlayer::_notification(int what) {
    switch (what) {
    case NOTIFICATION_READY:
        take_manual_control();
        break;
    case NOTIFICATION_ENTER_TREE:
        Gekko::get_singleton()->notify_sync_nodes_changed();
        break;
    case NOTIFICATION_EXIT_TREE:
        unmute_side_effects();
        Gekko::get_singleton()->notify_sync_nodes_changed();
        break;
    default:
        break;
    }
}

void GekkoAnimationPlayer::_bind_methods() {}
