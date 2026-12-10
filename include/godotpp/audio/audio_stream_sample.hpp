#ifndef GODOTPP_AUDIO_STREAM_SAMPLE_HPP
#define GODOTPP_AUDIO_STREAM_SAMPLE_HPP

#include "godotpp/audio/audio_stream.hpp"
#include "godotpp/core/error.hpp"

#include <vector>

namespace godot {

// AudioStreamSample - stores sound samples (Godot 3.6:
// scene/audio_stream_sample.h). Unlike Godot's PoolByteArray-based version, the
// PCM data here is a std::vector<float> of 32-bit float samples, interleaved
// when stereo (left/right, left/right, ...). Only the 32-bit float format is
// used for OpenAL upload; the `format` field is kept for API fidelity and
// defaults to FORMAT_32BIT_FLOAT.
class AudioStreamSample : public AudioStream {
public:
    enum Format {
        FORMAT_8BIT = 0,
        FORMAT_16BIT = 1,
        FORMAT_32BIT = 2,
        FORMAT_32BIT_FLOAT = 3,
    };
    enum LoopMode {
        LOOP_MODE_DISABLE = 0,
        LOOP_MODE_FORWARD = 1,
        LOOP_MODE_BACKWARD = 2,
    };

    AudioStreamSample() = default;
    ~AudioStreamSample() override = default;

    String get_class_name() const override { return "AudioStreamSample"; }

    // Raw PCM data (32-bit float, interleaved when stereo).
    void set_data(const std::vector<float>& p_data) { data = p_data; }
    const std::vector<float>& get_data() const { return data; }

    // Sample rate (samples per second).
    void set_mix_rate(int p_rate) { mix_rate = p_rate; }
    int get_mix_rate() const { return mix_rate; }

    // Whether the data is interleaved stereo (2 floats per frame).
    void set_stereo(bool p_stereo) { stereo = p_stereo; }
    bool is_stereo() const { return stereo; }

    // Loop region (in samples, within the data).
    void set_loop_begin(int p_begin) { loop_begin = p_begin; }
    int get_loop_begin() const { return loop_begin; }
    void set_loop_end(int p_end) { loop_end = p_end; }
    int get_loop_end() const { return loop_end; }

    // Loop mode.
    void set_loop_mode(LoopMode p_mode) { loop_mode = p_mode; }
    LoopMode get_loop_mode() const { return loop_mode; }

    // Sample format (informational; data is stored as 32-bit float).
    void set_format(Format p_format) { format = p_format; }
    Format get_format() const { return format; }

    // Length of the stream in seconds.
    float get_length() const override {
        if (mix_rate <= 0) {
            return 0.0f;
        }
        const int channels = stereo ? 2 : 1;
        const float frames = static_cast<float>(data.size()) / channels;
        return frames / static_cast<float>(mix_rate);
    }

    // Load an Ogg Vorbis file (libvorbis). Decodes to 32-bit float PCM,
    // interleaved when stereo. Returns OK on success, ERR_FILE_NOT_FOUND when
    // the file cannot be opened, or ERR_INVALID_DATA for corrupt data.
    Error load_ogg(const String& p_path);

protected:
    std::vector<float> data; // interleaved 32-bit float samples
    int mix_rate{44100};
    bool stereo{false};
    int loop_begin{0};
    int loop_end{0};
    LoopMode loop_mode{LOOP_MODE_DISABLE};
    Format format{FORMAT_32BIT_FLOAT};
};

} // namespace godot

#endif // GODOTPP_AUDIO_STREAM_SAMPLE_HPP
