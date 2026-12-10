// Audio tests (OpenAL-based AudioServer + AudioStreamSample + players).
//
// The data-structure tests always run. The server/player tests run the full
// playback path when an audio device is available (is_initialized() is true);
// otherwise they verify graceful degradation (no crash, no-op playback).

#include <iostream>
#include <cmath>
#include <vector>

#include "godotpp/audio/audio_stream.hpp"
#include "godotpp/audio/audio_stream_sample.hpp"
#include "godotpp/audio/audio_stream_player.hpp"
#include "godotpp/audio/audio_stream_player_3d.hpp"
#include "godotpp/audio/audio_server.hpp"

using namespace godot;

#define APPROX_EQ(a, b, eps) (std::abs((a) - (b)) < (eps))

#define CHECK(cond, msg) \
    do { if (!(cond)) { std::cerr << "FAIL: " << msg << std::endl; exit(1); } } while (0)

// A sample with p_frames frames at p_rate Hz, mono.
static AudioStreamSample* make_sample(int p_frames, int p_rate = 44100) {
    AudioStreamSample* sample = new AudioStreamSample();
    sample->set_data(std::vector<float>(p_frames, 0.5f));
    sample->set_mix_rate(p_rate);
    sample->set_stereo(false);
    return sample;
}

void test_audio_stream_sample_length() {
    std::cout << "Test: AudioStreamSample length" << std::endl;

    // Mono: 44100 samples at 44100 Hz = 1 second.
    AudioStreamSample* mono = make_sample(44100, 44100);
    if (!APPROX_EQ(mono->get_length(), 1.0f, 1e-3f)) {
        std::cerr << "FAIL: mono length must be 1.0s, got " << mono->get_length() << std::endl;
        delete mono;
        exit(1);
    }

    // Stereo: 44100 frames (88200 floats) at 44100 Hz = 1 second.
    AudioStreamSample* stereo = new AudioStreamSample();
    stereo->set_data(std::vector<float>(44100 * 2, 0.5f));
    stereo->set_mix_rate(44100);
    stereo->set_stereo(true);
    if (!APPROX_EQ(stereo->get_length(), 1.0f, 1e-3f)) {
        std::cerr << "FAIL: stereo length must be 1.0s, got " << stereo->get_length() << std::endl;
        delete stereo;
        delete mono;
        exit(1);
    }

    delete mono;
    delete stereo;
    std::cout << "PASS" << std::endl;
}

void test_audio_stream_sample_ogg() {
    std::cout << "Test: AudioStreamSample load_ogg (test_data/1.ogg)" << std::endl;

    // Error path: a missing file reports ERR_FILE_NOT_FOUND.
    AudioStreamSample missing;
    if (missing.load_ogg(String("/tmp/godotpp_nonexistent_12345.ogg")) != ERR_FILE_NOT_FOUND) {
        std::cerr << "FAIL: missing file should return ERR_FILE_NOT_FOUND" << std::endl;
        exit(1);
    }

    // Load the real file.
    AudioStreamSample sample;
    if (sample.load_ogg(String(GODOTPP_TEST_DATA "/1.ogg")) != OK) {
        std::cerr << "FAIL: load_ogg failed for " << GODOTPP_TEST_DATA "/1.ogg" << std::endl;
        exit(1);
    }

    // 1.ogg is a mono 11025 Hz Vorbis stream of 2066735 frames.
    CHECK(sample.get_mix_rate() == 11025, "sample rate");
    CHECK(!sample.is_stereo(), "mono");
    CHECK(sample.get_data().size() == 2066735, "sample count");
    CHECK(APPROX_EQ(sample.get_length(), 187.459f, 0.01f), "length");

    // The data has real content (not all zeros). Vorbis decoding can overshoot
    // the nominal [-1, 1] range by a few percent, so allow a small tolerance
    // (still catches gross errors like NaN or huge values).
    bool any_nonzero = false;
    bool in_range = true;
    for (float v : sample.get_data()) {
        if (v != 0.0f) {
            any_nonzero = true;
        }
        if (v < -1.05f || v > 1.05f) {
            in_range = false;
        }
    }
    CHECK(any_nonzero, "data has non-zero content");
    CHECK(in_range, "data within [-1.05, 1.05]");

    std::cout << "PASS" << std::endl;
}

void test_audio_server() {
    std::cout << "Test: AudioServer initialization + playback" << std::endl;

    AudioServer* server = AudioServer::get_singleton();
    server->initialize();

    if (!server->is_initialized()) {
        std::cout << "  (no audio device available; verifying graceful degradation)" << std::endl;
        AudioStreamSample* sample = make_sample(1000);
        AudioServer::Playback* pb = server->create_playback(sample, false, 1.0f, false);
        if (pb != nullptr) {
            std::cerr << "FAIL: create_playback must return nullptr when not initialized" << std::endl;
            delete sample;
            exit(1);
        }
        delete sample;
        server->shutdown();
        std::cout << "PASS" << std::endl;
        return;
    }

    std::cout << "  (audio device available; testing playback, mix_rate=" << server->get_mix_rate() << ")" << std::endl;

    AudioStreamSample* sample = make_sample(44100, 44100);
    AudioServer::Playback* pb = server->create_playback(sample, false, 1.0f, false);
    if (!pb) {
        std::cerr << "FAIL: create_playback returned nullptr" << std::endl;
        delete sample;
        server->shutdown();
        exit(1);
    }

    if (server->is_playing(pb)) {
        std::cerr << "FAIL: playback must not be playing before play()" << std::endl;
        server->destroy_playback(pb);
        delete sample;
        server->shutdown();
        exit(1);
    }

    server->play(pb);
    if (!server->is_playing(pb)) {
        std::cerr << "FAIL: playback must be playing after play()" << std::endl;
        server->destroy_playback(pb);
        delete sample;
        server->shutdown();
        exit(1);
    }

    server->stop(pb);
    if (server->is_playing(pb)) {
        std::cerr << "FAIL: playback must not be playing after stop()" << std::endl;
        server->destroy_playback(pb);
        delete sample;
        server->shutdown();
        exit(1);
    }

    // Volume / pitch / loop are accepted without error.
    server->set_volume_db(pb, -6.0f);
    server->set_pitch(pb, 1.5f);
    server->set_loop(pb, true);

    server->destroy_playback(pb);
    delete sample;
    server->shutdown();
    std::cout << "PASS" << std::endl;
}

void test_audio_stream_player() {
    std::cout << "Test: AudioStreamPlayer play/stop" << std::endl;

    AudioServer* server = AudioServer::get_singleton();
    server->initialize();

    AudioStreamSample* sample = make_sample(44100, 44100);

    AudioStreamPlayer* player = new AudioStreamPlayer();
    player->set_stream(sample);
    player->set_volume_db(-3.0f);
    player->set_pitch_scale(1.0f);
    player->set_loop(false);

    player->play();
    if (server->is_initialized() && !player->is_playing()) {
        std::cerr << "FAIL: player must be playing after play() (device available)" << std::endl;
        delete player;
        delete sample;
        server->shutdown();
        exit(1);
    }

    player->stop();
    if (player->is_playing()) {
        std::cerr << "FAIL: player must not be playing after stop()" << std::endl;
        delete player;
        delete sample;
        server->shutdown();
        exit(1);
    }

    delete player;
    delete sample;
    server->shutdown();
    std::cout << "PASS" << std::endl;
}

void test_audio_stream_player_3d() {
    std::cout << "Test: AudioStreamPlayer3D positional properties" << std::endl;

    AudioServer* server = AudioServer::get_singleton();
    server->initialize();

    AudioStreamSample* sample = make_sample(44100, 44100);

    AudioStreamPlayer3D* player = new AudioStreamPlayer3D();
    player->set_stream(sample);
    player->set_max_distance(10.0f);
    player->set_panning_strength(0.8f);
    player->set_unit_size(1.0f);
    player->set_attenuation_filter_cutoff_hz(5000.0f);
    player->set_attenuation_filter_db(-24.0f);
    player->set_attenuation_model(0);

    if (player->get_max_distance() != 10.0f ||
        player->get_panning_strength() != 0.8f ||
        player->get_unit_size() != 1.0f ||
        player->get_attenuation_filter_cutoff_hz() != 5000.0f ||
        player->get_attenuation_filter_db() != -24.0f ||
        player->get_attenuation_model() != 0) {
        std::cerr << "FAIL: AudioStreamPlayer3D positional properties not stored correctly" << std::endl;
        delete player;
        delete sample;
        server->shutdown();
        exit(1);
    }

    // Playing a 3D player must not crash (position update is a no-op without a
    // Spatial parent / without a device).
    player->play();
    player->stop();

    delete player;
    delete sample;
    server->shutdown();
    std::cout << "PASS" << std::endl;
}

int main() {
    test_audio_stream_sample_length();
    test_audio_stream_sample_ogg();
    test_audio_server();
    test_audio_stream_player();
    test_audio_stream_player_3d();
    std::cout << "All audio tests passed." << std::endl;
    return 0;
}
