#ifndef GODOTPP_AUDIO_STREAM_PLAYER_3D_HPP
#define GODOTPP_AUDIO_STREAM_PLAYER_3D_HPP

#include "godotpp/audio/audio_stream_player.hpp"
#include "godotpp/core/math.hpp"

namespace godot {

// AudioStreamPlayer3D - plays a sound positionally (Godot 3.6:
// scene/audio_stream_player_3d.h). Extends AudioStreamPlayer; the sound's
// position in 3D space is tracked from this node's global position each frame,
// so the sound appears to come from the node's location relative to the
// listener (the "ear", set via AudioServer::set_listener_position).
class AudioStreamPlayer3D : public AudioStreamPlayer {
public:
    AudioStreamPlayer3D() {
        is_3d_ = true;
    }

    ~AudioStreamPlayer3D() override = default;

    String get_class_name() const override { return "AudioStreamPlayer3D"; }

    // Distance at which the sound is fully attenuated (0 = no distance falloff).
    void set_max_distance(float p_max_distance) { max_distance = p_max_distance; }
    float get_max_distance() const { return max_distance; }

    // Panning strength (0..1).
    void set_panning_strength(float p_strength) { panning_strength = p_strength; }
    float get_panning_strength() const { return panning_strength; }

    // Unit size (scene scale factor for distance).
    void set_unit_size(float p_size) { unit_size = p_size; }
    float get_unit_size() const { return unit_size; }

    // Low-pass filter cutoff (Hz) applied to distant sounds.
    void set_attenuation_filter_cutoff_hz(float p_hz) { attenuation_filter_cutoff_hz = p_hz; }
    float get_attenuation_filter_cutoff_hz() const { return attenuation_filter_cutoff_hz; }

    // Low-pass filter attenuation (dB) applied to distant sounds.
    void set_attenuation_filter_db(float p_db) { attenuation_filter_db = p_db; }
    float get_attenuation_filter_db() const { return attenuation_filter_db; }

    // Attenuation model (0 = inverse, 1 = inverse-squared, 2 = linear, 3 = log).
    void set_attenuation_model(int p_model) { attenuation_model = p_model; }
    int get_attenuation_model() const { return attenuation_model; }

    // Node callbacks.
    void _process(float p_delta) override;

protected:
    float max_distance{0.0f};
    float panning_strength{1.0f};
    float unit_size{1.0f};
    float attenuation_filter_cutoff_hz{5000.0f};
    float attenuation_filter_db{-24.0f};
    int attenuation_model{0};
};

} // namespace godot

#endif // GODOTPP_AUDIO_STREAM_PLAYER_3D_HPP
