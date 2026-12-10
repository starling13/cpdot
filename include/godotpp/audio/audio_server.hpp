#ifndef GODOTPP_AUDIO_SERVER_HPP
#define GODOTPP_AUDIO_SERVER_HPP

#include <AL/al.h>
#include <AL/alc.h>

#include "godotpp/audio/audio_stream_sample.hpp"
#include "godotpp/core/math.hpp"

#include <vector>

namespace godot {

// AudioServer - the audio backend singleton (Godot 3.6:
// audio/audio_server.h). It owns the OpenAL context and all sound sources.
// Players (AudioStreamPlayer / AudioStreamPlayer3D) create "playback" handles
// through the server; the server manages the underlying OpenAL buffers and
// sources and keeps them in sync.
//
// The OpenAL backend uses the system <AL/al.h> / <AL/alc.h> headers (the
// libopenal-dev package), which match the installed libopenal.so.1. If no audio
// device can be opened (e.g. a headless environment), initialize() fails and
// all playback operations become no-ops; is_initialized() reports the state.
class AudioServer {
public:
    // Opaque playback handle, created by create_playback() and owned by the
    // server. Players hold a Playback* and call the server's methods on it;
    // only AudioServer (a friend) accesses the fields.
    struct Playback {
        friend class AudioServer;
        ALuint source{0};
        // The stream is split into a queue of buffers (chunks). A single
        // buffer for the whole stream fails silently on this OpenAL build for
        // long files (~4 MB / ~2M frames), so we chunk and queue them instead.
        std::vector<ALuint> buffers;
        AudioStreamSample* sample{nullptr};
        bool active{false};
        bool paused{false};
        bool loop{false};
        bool is_3d{false};
        float pitch{1.0f};
        float volume_db{0.0f};
        Vector3 position{Vector3::ZERO};
    };

    static AudioServer* get_singleton();

    ~AudioServer();

    // OpenAL context lifecycle. Idempotent: calling initialize() when already
    // initialized does nothing. shutdown() releases the context; it can be
    // called repeatedly.
    void initialize();
    void shutdown();
    bool is_initialized() const;
    float get_mix_rate() const;

    // Master volume (dB). Applied as a multiplier to every source.
    void set_master_volume_db(float p_db);
    float get_master_volume_db() const;

    // Listener ("ear") position/orientation for positional audio. The listener
    // is OpenAL object 0.
    void set_listener_position(const Vector3& p_position);
    void set_listener_orientation(const Vector3& p_forward, const Vector3& p_up);

    // Playback management (player-facing). All of these are no-ops when the
    // server is not initialized or the playback is null.
    Playback* create_playback(AudioStreamSample* p_sample, bool p_loop, float p_pitch_scale, bool p_is_3d);
    void destroy_playback(Playback* p_playback);
    void play(Playback* p_playback);
    void stop(Playback* p_playback);
    void pause(Playback* p_playback);
    void resume(Playback* p_playback);
    void seek(Playback* p_playback, float p_position);
    float get_playback_position(Playback* p_playback) const;
    bool is_playing(Playback* p_playback) const;
    bool is_paused(Playback* p_playback) const;
    void set_volume_db(Playback* p_playback, float p_db);
    void set_pitch(Playback* p_playback, float p_pitch_scale);
    void set_loop(Playback* p_playback, bool p_loop);
    void update_position(Playback* p_playback, const Vector3& p_position);

private:
    AudioServer();
    // atexit hook: the singleton is intentionally never deleted (project
    // convention), so release the OpenAL device at program exit.
    static void shutdown_static();

    void apply_source_gain(Playback* p_playback);
    void create_buffers(AudioStreamSample* p_sample, std::vector<ALuint>& p_buffers);

    ALCdevice* device_{nullptr};
    ALCcontext* context_{nullptr};
    bool initialized_{false};
    float mix_rate_{0.0f};
    float master_volume_db_{0.0f};

    std::vector<Playback*> playbacks_;
};

} // namespace godot

#endif // GODOTPP_AUDIO_SERVER_HPP
