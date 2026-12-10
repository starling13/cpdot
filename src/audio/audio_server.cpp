#include "godotpp/audio/audio_server.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>

namespace godot {

AudioServer* AudioServer::get_singleton() {
    // Project convention (see SceneTree / PhysicsServer): the singleton is
    // intentionally never deleted.
    static AudioServer* instance = nullptr;
    if (!instance) {
        instance = new AudioServer();
    }
    return instance;
}

AudioServer::AudioServer() {
    // The singleton is intentionally never deleted (project convention), so
    // register an atexit hook to release the OpenAL device at program exit.
    std::atexit(&AudioServer::shutdown_static);
}

AudioServer::~AudioServer() {
    shutdown();
}

void AudioServer::shutdown_static() {
    AudioServer* instance = get_singleton();
    if (instance) {
        instance->shutdown();
    }
}

void AudioServer::initialize() {
    if (initialized_) {
        return;
    }
    // Note: this libopenal build takes a single device name (null = default)
    // and an attribute list (null = defaults), and reports errors per device.
    device_ = alcOpenDevice(nullptr);
    if (!device_ || alcGetError(device_) != ALC_NO_ERROR) {
        std::cerr << "AudioServer: failed to open an audio device." << std::endl;
        if (device_) {
            alcCloseDevice(device_);
            device_ = nullptr;
        }
        return;
    }
    context_ = alcCreateContext(device_, nullptr);
    if (!context_ || alcGetError(device_) != ALC_NO_ERROR) {
        std::cerr << "AudioServer: failed to create an audio context." << std::endl;
        alcCloseDevice(device_);
        device_ = nullptr;
        return;
    }
    alcMakeContextCurrent(context_);
    int rate = 0;
    alcGetIntegerv(device_, ALC_FREQUENCY, 1, &rate);
    mix_rate_ = static_cast<float>(rate);
    initialized_ = true;
}

void AudioServer::shutdown() {
    if (!initialized_) {
        return;
    }
    for (Playback* pb : playbacks_) {
        if (pb->source) {
            alDeleteSources(1, &pb->source);
        }
        for (ALuint buffer : pb->buffers) {
            alDeleteBuffers(1, &buffer);
        }
        delete pb;
    }
    playbacks_.clear();
    if (context_) {
        alcDestroyContext(context_);
        context_ = nullptr;
    }
    if (device_) {
        alcCloseDevice(device_);
        device_ = nullptr;
    }
    initialized_ = false;
}

bool AudioServer::is_initialized() const { return initialized_; }
float AudioServer::get_mix_rate() const { return mix_rate_; }

void AudioServer::set_master_volume_db(float p_db) {
    master_volume_db_ = p_db;
    for (Playback* pb : playbacks_) {
        apply_source_gain(pb);
    }
}

float AudioServer::get_master_volume_db() const { return master_volume_db_; }

void AudioServer::set_listener_position(const Vector3& p_position) {
    if (!initialized_) {
        return;
    }
    alListener3f(AL_POSITION, p_position.x, p_position.y, p_position.z);
}

void AudioServer::set_listener_orientation(const Vector3& p_forward, const Vector3& p_up) {
    if (!initialized_) {
        return;
    }
    const ALfloat values[6] = {p_forward.x, p_forward.y, p_forward.z, p_up.x, p_up.y, p_up.z};
    alListenerfv(AL_ORIENTATION, values);
}

AudioServer::Playback* AudioServer::create_playback(AudioStreamSample* p_sample, bool p_loop, float p_pitch_scale, bool p_is_3d) {
    if (!p_sample) {
        return nullptr;
    }
    initialize();
    if (!initialized_) {
        return nullptr;
    }
    Playback* pb = new Playback();
    pb->sample = p_sample;
    pb->loop = p_loop;
    pb->pitch = p_pitch_scale;
    pb->is_3d = p_is_3d;
    create_buffers(p_sample, pb->buffers);
    alGenSources(1, &pb->source);
    if (!pb->buffers.empty()) {
        alSourcei(pb->source, AL_BUFFER, static_cast<ALint>(pb->buffers[0]));
        // Queue all chunks so the source plays through the whole stream.
        alSourceQueueBuffers(pb->source, static_cast<ALsizei>(pb->buffers.size()),
                             pb->buffers.data());
    }
    alSourcei(pb->source, AL_LOOPING, p_loop ? AL_TRUE : AL_FALSE);
    alSourcef(pb->source, AL_PITCH, p_pitch_scale);
    apply_source_gain(pb);
    playbacks_.push_back(pb);
    return pb;
}

void AudioServer::destroy_playback(Playback* p_playback) {
    if (!p_playback) {
        return;
    }
    if (p_playback->source) {
        alDeleteSources(1, &p_playback->source);
    }
    for (ALuint buffer : p_playback->buffers) {
        alDeleteBuffers(1, &buffer);
    }
    p_playback->buffers.clear();
    for (size_t i = 0; i < playbacks_.size(); ++i) {
        if (playbacks_[i] == p_playback) {
            playbacks_.erase(playbacks_.begin() + i);
            break;
        }
    }
    delete p_playback;
}

void AudioServer::play(Playback* p_playback) {
    if (!p_playback || !p_playback->source) {
        return;
    }
    alSourcePlay(p_playback->source);
    p_playback->active = true;
    p_playback->paused = false;
}

void AudioServer::stop(Playback* p_playback) {
    if (!p_playback || !p_playback->source) {
        return;
    }
    alSourceStop(p_playback->source);
    p_playback->active = false;
    p_playback->paused = false;
}

void AudioServer::pause(Playback* p_playback) {
    if (!p_playback || !p_playback->source || !p_playback->active) {
        return;
    }
    alSourcePause(p_playback->source);
    p_playback->paused = true;
}

void AudioServer::resume(Playback* p_playback) {
    if (!p_playback || !p_playback->source || !p_playback->paused) {
        return;
    }
    alSourcePlay(p_playback->source);
    p_playback->paused = false;
}

void AudioServer::seek(Playback* p_playback, float p_position) {
    if (!p_playback || !p_playback->source) {
        return;
    }
    // Position in seconds -> sample offset.
    alSourcei(p_playback->source, AL_SAMPLE_OFFSET, static_cast<ALint>(p_position * mix_rate_));
}

float AudioServer::get_playback_position(Playback* p_playback) const {
    if (!p_playback || !p_playback->source) {
        return 0.0f;
    }
    ALint offset = 0;
    alGetSourcei(p_playback->source, AL_SAMPLE_OFFSET, &offset);
    return static_cast<float>(offset) / mix_rate_;
}

bool AudioServer::is_playing(Playback* p_playback) const {
    return p_playback != nullptr && p_playback->active && !p_playback->paused;
}

bool AudioServer::is_paused(Playback* p_playback) const {
    return p_playback != nullptr && p_playback->paused;
}

void AudioServer::set_volume_db(Playback* p_playback, float p_db) {
    if (!p_playback) {
        return;
    }
    p_playback->volume_db = p_db;
    apply_source_gain(p_playback);
}

void AudioServer::set_pitch(Playback* p_playback, float p_pitch_scale) {
    if (!p_playback || !p_playback->source) {
        return;
    }
    p_playback->pitch = p_pitch_scale;
    alSourcef(p_playback->source, AL_PITCH, p_pitch_scale);
}

void AudioServer::set_loop(Playback* p_playback, bool p_loop) {
    if (!p_playback || !p_playback->source) {
        return;
    }
    p_playback->loop = p_loop;
    alSourcei(p_playback->source, AL_LOOPING, p_loop ? AL_TRUE : AL_FALSE);
}

void AudioServer::update_position(Playback* p_playback, const Vector3& p_position) {
    if (!p_playback || !p_playback->source || !p_playback->is_3d) {
        return;
    }
    alSource3f(p_playback->source, AL_POSITION, p_position.x, p_position.y, p_position.z);
}

void AudioServer::apply_source_gain(Playback* p_playback) {
    if (!p_playback || !p_playback->source) {
        return;
    }
    const float master = powf(10.0f, master_volume_db_ / 20.0f);
    const float player = powf(10.0f, p_playback->volume_db / 20.0f);
    alSourcef(p_playback->source, AL_GAIN, master * player);
}

void AudioServer::create_buffers(AudioStreamSample* p_sample, std::vector<ALuint>& p_buffers) {
    const std::vector<float>& data = p_sample->get_data();
    if (data.empty()) {
        return;
    }
    const bool stereo = p_sample->is_stereo();
    const int channels = stereo ? 2 : 1;
    const int frames = static_cast<int>(data.size()) / channels;
    const int mix_rate = p_sample->get_mix_rate();
    // This libopenal build only supports 8/16-bit buffer formats (no float),
    // so convert the 32-bit float data to 16-bit before upload.
    std::vector<short> samples(data.size());
    for (size_t i = 0; i < data.size(); ++i) {
        float v = data[i];
        if (v > 1.0f) {
            v = 1.0f;
        } else if (v < -1.0f) {
            v = -1.0f;
        }
        samples[i] = static_cast<short>(v * 32767.0f);
    }
    // Split the stream into chunks. A single buffer for the whole stream fails
    // silently on this OpenAL build for long files (~4 MB / ~2M frames),
    // leaving the source with an empty buffer and no sound. Chunking keeps each
    // buffer well under the limit so the source plays through the whole stream.
    // ~10 s per chunk, capped to stay safely below the limit even at high rates.
    int chunk_frames = mix_rate * 10;
    const int max_chunk_frames = 1000000;
    if (chunk_frames > max_chunk_frames) {
        chunk_frames = max_chunk_frames;
    }
    if (chunk_frames < 1) {
        chunk_frames = 1;
    }
    for (int start = 0; start < frames; start += chunk_frames) {
        const int end = std::min(start + chunk_frames, frames);
        const int chunk = end - start;
        ALuint buffer;
        alGenBuffers(1, &buffer);
        alBufferData(buffer, stereo ? AL_FORMAT_STEREO16 : AL_FORMAT_MONO16,
                     samples.data() + static_cast<size_t>(start) * channels,
                     chunk, mix_rate);
        p_buffers.push_back(buffer);
    }
}

} // namespace godot
