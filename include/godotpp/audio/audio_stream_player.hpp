#ifndef GODOTPP_AUDIO_STREAM_PLAYER_HPP
#define GODOTPP_AUDIO_STREAM_PLAYER_HPP

#include "godotpp/audio/audio_stream.hpp"
#include "godotpp/audio/audio_server.hpp"
#include "godotpp/scene/node.hpp"

namespace godot {

// AudioStreamPlayer - plays an audio stream non-positionally (Godot 3.6:
// scene/audio_stream_player.h). The actual playback is managed by the
// AudioServer (which owns the OpenAL source/buffer); this node holds the
// stream and a Playback* handle and exposes the player-level properties
// (volume, pitch, loop, autoplay, pause).
//
// The stream must be an AudioStreamSample to actually play; other stream types
// are accepted for API fidelity but will not produce sound.
class AudioStreamPlayer : public Node {
public:
    AudioStreamPlayer() {
        set_process(true);
    }

    ~AudioStreamPlayer() override {
        if (playback_) {
            AudioServer::get_singleton()->destroy_playback(playback_);
            playback_ = nullptr;
        }
    }

    String get_class_name() const override { return "AudioStreamPlayer"; }

    // Stream.
    void set_stream(AudioStream* p_stream) {
        if (p_stream == stream) {
            return;
        }
        // A changed stream invalidates any existing playback.
        if (playback_) {
            AudioServer::get_singleton()->destroy_playback(playback_);
            playback_ = nullptr;
        }
        stream = p_stream;
    }
    AudioStream* get_stream() const { return stream; }

    // Volume (dB).
    void set_volume_db(float p_db) {
        volume_db = p_db;
        if (playback_) {
            AudioServer::get_singleton()->set_volume_db(playback_, p_db);
        }
    }
    float get_volume_db() const { return volume_db; }

    // Pitch scale (1.0 = normal).
    void set_pitch_scale(float p_scale) {
        pitch_scale = p_scale;
        if (playback_) {
            AudioServer::get_singleton()->set_pitch(playback_, p_scale);
        }
    }
    float get_pitch_scale() const { return pitch_scale; }

    // Loop the stream.
    void set_loop(bool p_loop) {
        loop = p_loop;
        if (playback_) {
            AudioServer::get_singleton()->set_loop(playback_, p_loop);
        }
    }
    bool is_looping() const { return loop; }

    // Autoplay when the node becomes ready.
    void set_autoplay(bool p_autoplay) { autoplay = p_autoplay; }
    bool is_autoplay() const { return autoplay; }

    // Playback state.
    bool is_playing() const {
        return AudioServer::get_singleton()->is_playing(playback_);
    }
    bool is_stream_paused() const {
        return AudioServer::get_singleton()->is_paused(playback_);
    }

    // Play the stream from p_from_position seconds (default 0).
    void play(float p_from_position = 0.0f);
    // Stop the stream.
    void stop();
    // Pause the stream.
    void pause();
    // Resume the stream.
    void resume();
    // Seek to p_to_position seconds.
    void seek(float p_to_position);
    // Current playback position in seconds.
    float get_playback_position() const;

    // Node callbacks.
    void _ready() override;
    void _process(float p_delta) override;

protected:
    AudioStream* stream{nullptr};
    AudioServer::Playback* playback_{nullptr};
    bool loop{false};
    bool autoplay{false};
    float pitch_scale{1.0f};
    float volume_db{0.0f};
    // Whether this player is positional (AudioStreamPlayer3D sets this true).
    bool is_3d_{false};
};

} // namespace godot

#endif // GODOTPP_AUDIO_STREAM_PLAYER_HPP
