#pragma once

#include <godot_cpp/classes/animation.hpp>
#include <godot_cpp/classes/animation_player.hpp>
#include <vector>

namespace godot {

class GekkoAnimationPlayer : public AnimationPlayer {
    GDCLASS(GekkoAnimationPlayer, AnimationPlayer)

  public:
    GekkoAnimationPlayer();

    void tick(bool resimulating, double tick_length);
    Array save_state();
    void load_state(const Array& state);

  protected:
    static void _bind_methods();
    void _notification(int what);

  private:
    struct MutedTrack {
        Ref<Animation> animation;
        int track;
    };

    void take_manual_control();
    void mute_side_effects();
    void unmute_side_effects();

    std::vector<MutedTrack> muted_tracks;
    bool muted = false;
};

} // namespace godot
