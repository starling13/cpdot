// Demo 07 - sound (OpenAL).
//
// Demonstrates the basic sound capabilities: an AudioServer (OpenAL backend),
// an AudioStreamSample (PCM data), an AudioStreamPlayer (non-positional
// playback), and an AudioStreamPlayer3D (positional playback).
//
// A looping tone plays on start. Press Space to play a one-shot tone. ESC or
// window close to quit. If no audio device is available, the AudioServer
// reports it and the players are no-ops (the window still opens).

#include <cmath>
#include <iostream>
#include <vector>

#include "godotpp/engine.hpp"
#include "godotpp/render/sdl_window.hpp"
#include "godotpp/scene/node.hpp"
#include "godotpp/scene/spatial.hpp"
#include "godotpp/audio/audio_stream_sample.hpp"
#include "godotpp/audio/audio_stream_player.hpp"
#include "godotpp/audio/audio_stream_player_3d.hpp"
#include "godotpp/audio/audio_server.hpp"

using namespace godot;

// Generate a sine-wave tone of p_frequency Hz for p_frames samples at p_rate Hz.
static Ref<AudioStreamSample> make_tone(float p_frequency, int p_frames, int p_rate = 44100) {
    AudioStreamSample* sample = new AudioStreamSample();
    std::vector<float> data(p_frames);
    for (int i = 0; i < p_frames; ++i) {
        data[i] = 0.5f * std::sin(2.0f * 3.14159265f * p_frequency * i / p_rate);
    }
    sample->set_data(data);
    sample->set_mix_rate(p_rate);
    sample->set_stereo(false);
    return Ref<AudioStreamSample>(sample);
}

// Drives the sound players from keyboard input and keeps the sample resources
// alive for the scene's lifetime.
class SoundController : public Node {
public:
    SoundController() { set_process(true); }

    String get_class_name() const override { return "SoundController"; }

    void set_players(AudioStreamPlayer* p_loop, AudioStreamPlayer* p_shot,
                     Ref<AudioStreamSample> p_loop_tone, Ref<AudioStreamSample> p_shot_tone) {
        loop_player = p_loop;
        shot_player = p_shot;
        loop_tone = p_loop_tone;
        shot_tone = p_shot_tone;
    }

    void set_positional_player(AudioStreamPlayer* p_player, Ref<AudioStreamSample> p_tone) {
        pos_player = p_player;
        pos_tone = p_tone;
    }

    void _input(const SDLWindow::InputState& p_input) override {
        input_ = p_input;
    }

    void _process(float p_delta) override {
        (void)p_delta;
        // Keep the listener ("ear") at a fixed position so the positional tone
        // (emitted at the origin) has a direction relative to it.
        AudioServer::get_singleton()->set_listener_position(Vector3(0.0f, 0.0f, -10.0f));
        if (input_.key_space) {
            shot_player->play();
        }
        if (input_.key_shift) {
            pos_player->play();
        }
    }

private:
    AudioStreamPlayer* loop_player{nullptr};
    AudioStreamPlayer* shot_player{nullptr};
    AudioStreamPlayer* pos_player{nullptr};
    Ref<AudioStreamSample> loop_tone;
    Ref<AudioStreamSample> shot_tone;
    Ref<AudioStreamSample> pos_tone;
    SDLWindow::InputState input_;
};

static Node* build_scene() {
    Node* root = new Node();
    root->set_name("Scene");

    // Looping tone (A4 = 440 Hz), 1 second, autoplays.
    Ref<AudioStreamSample> loop_tone = make_tone(440.0f, 44100);
    AudioStreamPlayer* loop_player = new AudioStreamPlayer();
    loop_player->set_name("LoopPlayer");
    loop_player->set_stream(loop_tone.get_ptr());
    loop_player->set_loop(true);
    loop_player->set_volume_db(0.0f);
    loop_player->set_autoplay(true);
    root->add_child(loop_player);

    // One-shot tone (E5 = 660 Hz), 1 second, triggered by Space.
    Ref<AudioStreamSample> shot_tone = make_tone(660.0f, 44100);
    AudioStreamPlayer* shot_player = new AudioStreamPlayer();
    shot_player->set_name("ShotPlayer");
    shot_player->set_stream(shot_tone.get_ptr());
    shot_player->set_loop(false);
    shot_player->set_volume_db(0.0f);
    root->add_child(shot_player);

    // A positional player (E4 = 330 Hz) attached to a Spatial so it tracks the
    // Spatial's position. Triggered by Shift.
    Ref<AudioStreamSample> pos_tone = make_tone(330.0f, 44100);
    Spatial* emitter = new Spatial();
    emitter->set_name("Emitter");
    emitter->set_position(Vector3(0.0f, 0.0f, 0.0f));
    root->add_child(emitter);
    AudioStreamPlayer3D* pos_player = new AudioStreamPlayer3D();
    pos_player->set_name("PosPlayer");
    pos_player->set_stream(pos_tone.get_ptr());
    pos_player->set_loop(false);
    pos_player->set_volume_db(0.0f);
    pos_player->set_max_distance(10.0f);
    emitter->add_child(pos_player);

    // Keep the sample resources alive and wire up the controller.
    SoundController* controller = new SoundController();
    controller->set_name("SoundController");
    controller->set_players(loop_player, shot_player, loop_tone, shot_tone);
    root->add_child(controller);

    // The controller also triggers the positional player on Shift.
    controller->set_positional_player(pos_player, pos_tone);

    return root;
}

int main() {
    std::cout << "=== GodotPP demo 07: sound (OpenAL) ===" << std::endl;

    Engine engine;
    engine.set_window_title("GodotPP - 07 Sound");
    engine.set_window_size(1280, 720);
    engine.set_render_fps(60);
    engine.set_physics_step(1.0f / 60.0f);
    engine.set_thread_model(Engine::SINGLE);

    engine.set_root(build_scene());

    std::cout << "Looping tone playing. Space = one-shot tone, Shift = positional tone, ESC to quit." << std::endl;

    engine.run();

    std::cout << "Bye." << std::endl;
    return 0;
}
