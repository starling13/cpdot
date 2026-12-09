#ifndef GODOTPP_AUDIO_STREAM_HPP
#define GODOTPP_AUDIO_STREAM_HPP

#include "godotpp/scene/resource.hpp"

namespace godot {

// AudioStream - base class for audio streams (Godot 3.6:
// scene/audio_stream.h). Audio streams are used for sound effects and music
// playback. Subclasses (e.g. AudioStreamSample) store the actual PCM data and
// report the stream length in seconds via get_length().
class AudioStream : public Resource {
public:
    AudioStream() = default;
    ~AudioStream() override = default;

    String get_class_name() const override { return "AudioStream"; }

    // Length of the stream in seconds (0 for an empty/unknown stream).
    virtual float get_length() const { return 0.0f; }

protected:
    AudioStream(const AudioStream&) = delete;
    AudioStream& operator=(const AudioStream&) = delete;
};

} // namespace godot

#endif // GODOTPP_AUDIO_STREAM_HPP
