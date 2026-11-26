// Engine / SceneTree frame-semantics tests:
//  - _physics_process runs once per fixed step (dt = fixed step) while
//    _process gets the variable frame delta, in Godot's per-frame order
//  - queue_free is deferred and processed at the end of a frame tick
//  - SceneTree::get_singleton() returns the active Engine's tree

#include <cmath>
#include <iostream>
#include <vector>

#include "godotpp/engine.hpp"
#include "godotpp/scene/node.hpp"
#include "godotpp/physics/physics_server.hpp"

using namespace godot;

#define CHECK(cond, msg) \
    do { if (!(cond)) { std::cerr << "FAIL: " << msg << std::endl; exit(1); } } while (0)

// Records the deltas it receives in _process / _physics_process and the order
// of the callbacks ('P' = physics, 'p' = process).
class Recorder : public Node {
public:
    String get_class_name() const override { return "Recorder"; }
    void _process(float p_delta) override {
        process_deltas.push_back(p_delta);
        events.push_back('p');
    }
    void _physics_process(float p_delta) override {
        physics_deltas.push_back(p_delta);
        events.push_back('P');
    }

    std::vector<float> process_deltas;
    std::vector<float> physics_deltas;
    std::vector<char> events;
};

// NOTE: this test must stay the first PhysicsServer user in this binary - it
// relies on a fresh (zero) step accumulator, and its pump sizes keep >= 0.25
// fixed-step margins away from any accumulation boundary.
void test_physics_process_fixed_steps() {
    std::cout << "Test: _physics_process per fixed step, _process with variable dt" << std::endl;

    SceneTree tree;
    Node* root = new Node();
    root->set_name("Root");
    tree.set_root(root); // caller keeps ownership (project convention)

    Recorder* rec = new Recorder();
    rec->set_name("Rec");
    rec->set_physics_process(true);
    rec->set_process(true);
    root->add_child(rec);

    const float step = PhysicsServer::get_singleton()->get_fixed_step(); // 1/60 default

    // Three full steps plus a half-step of slack: exactly three fixed steps.
    int steps = Engine::pump_physics(tree, step * 3.4f);
    CHECK(steps == 3, "3.4 fixed steps must run exactly three sub-steps");
    CHECK(rec->physics_deltas.size() == 3, "_physics_process must run once per fixed step");
    for (float d : rec->physics_deltas) {
        CHECK(std::abs(d - step) < 1e-6f, "each _physics_process delta must be the fixed step");
    }

    // Sub-step accumulation: 0.4 + 0.3 = 0.7 of a step -> nothing yet.
    Engine::pump_physics(tree, step * 0.3f);
    CHECK(rec->physics_deltas.size() == 3, "a partial step must not run _physics_process");

    // 0.7 + 0.35 = 1.05 steps -> exactly one more fixed step.
    int steps2 = Engine::pump_physics(tree, step * 0.35f);
    CHECK(steps2 == 1 && rec->physics_deltas.size() == 4,
          "accumulated partials must run exactly one fixed step");

    // Variable-delta process: once per frame with the real frame time, and it
    // runs AFTER the physics callbacks of that frame (Godot order).
    tree.process(0.1f);
    CHECK(rec->process_deltas.size() == 1, "_process must run once per frame");
    CHECK(std::abs(rec->process_deltas[0] - 0.1f) < 1e-6f,
          "_process delta must be the variable frame dt");
    bool order_ok = !rec->events.empty() && rec->events.back() == 'p';
    for (size_t i = 0; i + 1 < rec->events.size(); ++i) {
        if (rec->events[i] != 'P') order_ok = false;
    }
    CHECK(order_ok, "all _physics_process calls must precede the frame's _process");

    std::cout << "PASS" << std::endl;
}

void test_queue_free_end_of_frame() {
    std::cout << "Test: queue_free is processed at end of frame" << std::endl;

    SceneTree tree;
    Node* root = new Node();
    root->set_name("Root");
    tree.set_root(root); // caller keeps ownership (project convention)

    Node* child = new Node();
    child->set_name("Child");
    root->add_child(child);
    CHECK(child->is_inside_tree(), "child must be inside the tree after add_child");

    child->queue_free();
    // Still alive and attached: deletion is deferred to end of frame.
    CHECK(root->get_child_count() == 1, "queued node must stay attached until end of frame");

    // The Engine calls this at the end of every frame; one call = one frame tick.
    tree._process_queued_frees();
    CHECK(root->get_child_count() == 0, "queued node must be gone after one end-of-frame pass");

    std::cout << "PASS" << std::endl;
}

void test_singleton_returns_active_tree() {
    std::cout << "Test: SceneTree::get_singleton returns the active Engine tree" << std::endl;

    // No engine alive yet: standalone fallback (lazily created, never deleted).
    CHECK(SceneTree::get_active_tree() == nullptr, "no active tree before any Engine");
    SceneTree* standalone = SceneTree::get_singleton();
    CHECK(standalone != nullptr, "standalone singleton must exist without an Engine");

    {
        // Constructing an Engine registers its internal tree (no window is
        // created until run()).
        Engine engine;
        CHECK(SceneTree::get_singleton() == engine.get_scene_tree(),
              "get_singleton must return the live Engine's tree");
    }

    // After destruction the registration is cleared again.
    CHECK(SceneTree::get_active_tree() == nullptr, "active tree must clear when the Engine dies");
    CHECK(SceneTree::get_singleton() == standalone, "must fall back to the standalone tree");

    std::cout << "PASS" << std::endl;
}

int main() {
    std::cout << "=== GodotPP Engine Tests ===" << std::endl;
    std::cout << std::endl;

    test_physics_process_fixed_steps(); // first: fresh PhysicsServer accumulator
    test_queue_free_end_of_frame();
    test_singleton_returns_active_tree();

    std::cout << std::endl;
    std::cout << "All tests passed!" << std::endl;
    return 0;
}
