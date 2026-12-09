#include "godotpp/audio/audio_stream_player_3d.hpp"
#include "godotpp/audio/audio_server.hpp"
#include "godotpp/scene/spatial.hpp"

namespace godot {

void AudioStreamPlayer3D::_process(float p_delta) {
    (void)p_delta;
    if (!playback_) {
        return;
    }
    // This node is a Node (no position of its own). The sound's position is
    // taken from the parent node when it is a Spatial (the natural usage: add
    // the player as a child of the sound-emitting object, e.g. the car).
    Spatial* parent = dynamic_cast<Spatial*>(get_parent());
    const Vector3 pos = parent ? parent->get_global_position() : Vector3::ZERO;
    AudioServer::get_singleton()->update_position(playback_, pos);
}

} // namespace godot
