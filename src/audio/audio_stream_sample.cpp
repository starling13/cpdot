#include "godotpp/audio/audio_stream_sample.hpp"

#include <vorbis/vorbisfile.h>

#include <cstdio>
#include <cstdlib>
#include <vector>

namespace godot {

Error AudioStreamSample::load_ogg(const String& p_path) {
    // Distinguish "missing file" from corrupt data up front.
    FILE* probe = std::fopen(p_path.utf8(), "rb");
    if (!probe) {
        return ERR_FILE_NOT_FOUND;
    }
    std::fclose(probe);

    OggVorbis_File vf;
    if (ov_fopen(p_path.utf8(), &vf) != NOTOPEN) {
        return ERR_INVALID_DATA;
    }

    vorbis_info* info = ov_info(&vf, 0);
    if (!info) {
        ov_clear(&vf);
        return ERR_INVALID_DATA;
    }
    const int channels = info->channels;
    const int sample_rate = static_cast<int>(info->rate);
    if (channels <= 0 || sample_rate <= 0) {
        ov_clear(&vf);
        return ERR_INVALID_DATA;
    }

    const long total = ov_pcm_total(&vf, 0);
    if (total <= 0) {
        ov_clear(&vf);
        return ERR_INVALID_DATA;
    }

    // Read all frames in a loop (ov_read_float reads in chunks). The
    // pcm_channels arrays are allocated by libvorbis and freed by ov_clear,
    // so copy the data into our own buffer and do not free them here.
    std::vector<float> data;
    data.reserve(static_cast<size_t>(total) * channels);
    float** pcm_channels = nullptr;
    long remaining = total;
    while (remaining > 0) {
        const long frames = ov_read_float(&vf, &pcm_channels, static_cast<int>(remaining), nullptr);
        if (frames <= 0) {
            break;
        }
        for (long i = 0; i < frames; ++i) {
            for (int c = 0; c < channels; ++c) {
                data.push_back(pcm_channels[c][i]);
            }
        }
        remaining -= frames;
    }
    ov_clear(&vf);

    if (data.empty()) {
        return ERR_INVALID_DATA;
    }

    set_data(std::move(data));
    set_mix_rate(sample_rate);
    set_stereo(channels > 1);
    return OK;
}

} // namespace godot
