#include "godotpp/audio/audio_stream_player.hpp"
#include "godotpp/audio/audio_stream_sample.hpp"

namespace godot {

void AudioStreamPlayer::play(float p_from_position) {
    if (!stream) {
        return;
    }
    // Only AudioStreamSample carries PCM data; other stream types are accepted
    // for API fidelity but cannot be played.
    AudioStreamSample* sample = dynamic_cast<AudioStreamSample*>(stream);
    if (!sample) {
        return;
    }
    if (!playback_) {
        playback_ = AudioServer::get_singleton()->create_playback(
            sample, loop, pitch_scale, is_3d_);
        if (!playback_) {
            return; // no audio device available
        }
    }
    AudioServer::get_singleton()->seek(playback_, p_from_position);
    AudioServer::get_singleton()->play(playback_);
}

void AudioStreamPlayer::stop() {
    if (playback_) {
        AudioServer::get_singleton()->stop(playback_);
    }
}

void AudioStreamPlayer::pause() {
    if (playback_) {
        AudioServer::get_singleton()->pause(playback_);
    }
}

void AudioStreamPlayer::resume() {
    if (playback_) {
        AudioServer::get_singleton()->resume(playback_);
    }
}

void AudioStreamPlayer::seek(float p_to_position) {
    if (playback_) {
        AudioServer::get_singleton()->seek(playback_, p_to_position);
    }
}

float AudioStreamPlayer::get_playback_position() const {
    if (playback_) {
        return AudioServer::get_singleton()->get_playback_position(playback_);
    }
    return 0.0f;
}

void AudioStreamPlayer::_ready() {
    if (autoplay) {
        play();
    }
}

void AudioStreamPlayer::_process(float p_delta) {
    (void)p_delta;
}

} // namespace godot
