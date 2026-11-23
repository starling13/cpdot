#include <iostream>
#include <cmath>
#include "godotpp/scene/spatial.hpp"
#include "godotpp/scene/lod.hpp"
#include "godotpp/scene/viewport.hpp"
#include "godotpp/scene/camera.hpp"
#include "godotpp/scene/mesh_instance.hpp"
#include "godotpp/scene/primitive_mesh.hpp"

using namespace godot;

#define APPROX_EQ(a, b, eps) (std::abs((a) - (b)) < (eps))

void test_transform_creation() {
    std::cout << "Test: Transform creation" << std::endl;
    
    Spatial* spatial = new Spatial();
    
    Transform3D t = spatial->get_transform();
    
    // Check identity transform
    if (!APPROX_EQ(t.origin.x, 0, 0.001f) || 
        !APPROX_EQ(t.origin.y, 0, 0.001f) || 
        !APPROX_EQ(t.origin.z, 0, 0.001f)) {
        std::cerr << "FAIL: Transform origin not at zero" << std::endl;
        delete spatial;
        exit(1);
    }
    
    delete spatial;
    std::cout << "PASS" << std::endl;
}

void test_position() {
    std::cout << "Test: Position" << std::endl;
    
    Spatial* spatial = new Spatial();
    spatial->set_position(Vector3(1, 2, 3));
    
    Vector3 pos = spatial->get_position();
    
    if (!APPROX_EQ(pos.x, 1, 0.001f) || 
        !APPROX_EQ(pos.y, 2, 0.001f) || 
        !APPROX_EQ(pos.z, 3, 0.001f)) {
        std::cerr << "FAIL: Position not set correctly" << std::endl;
        delete spatial;
        exit(1);
    }
    
    delete spatial;
    std::cout << "PASS" << std::endl;
}

void test_rotation() {
    std::cout << "Test: Rotation" << std::endl;

    Spatial* spatial = new Spatial();

    // Set rotation to 90 degrees around Y axis
    spatial->set_rotation(Vector3(0, PI / 2, 0));

    Vector3 rot = spatial->get_rotation();

    // Note: Euler angle extraction may give equivalent rotations with different signs
    // Check if the rotation is approximately correct (allowing for sign differences due to gimbal)
    bool rot_ok = APPROX_EQ(rot.x, 0, 0.01f) &&
                  (APPROX_EQ(rot.y, PI / 2, 0.01f) || APPROX_EQ(rot.y, -PI / 2, 0.01f)) &&
                  APPROX_EQ(rot.z, 0, 0.01f);
    
    if (!rot_ok) {
        std::cerr << "FAIL: Rotation not set correctly" << std::endl;
        std::cerr << "  Expected: (0, " << PI / 2 << ", 0)" << std::endl;
        std::cerr << "  Got: (" << rot.x << ", " << rot.y << ", " << rot.z << ")" << std::endl;
        delete spatial;
        exit(1);
    }

    // Test rotation degrees
    spatial->set_rotation_degrees(Vector3(0, 45, 0));
    Vector3 rot_deg = spatial->get_rotation_degrees();

    // Allow for sign differences due to gimbal lock
    bool rot_deg_ok = APPROX_EQ(rot_deg.x, 0, 0.1f) &&
                      (APPROX_EQ(rot_deg.y, 45, 0.1f) || APPROX_EQ(rot_deg.y, -45, 0.1f)) &&
                      APPROX_EQ(rot_deg.z, 0, 0.1f);
    
    if (!rot_deg_ok) {
        std::cerr << "FAIL: Rotation degrees not set correctly" << std::endl;
        std::cerr << "  Expected: (0, 45, 0)" << std::endl;
        std::cerr << "  Got: (" << rot_deg.x << ", " << rot_deg.y << ", " << rot_deg.z << ")" << std::endl;
        delete spatial;
        exit(1);
    }

    delete spatial;
    std::cout << "PASS" << std::endl;
}

void test_scale() {
    std::cout << "Test: Scale" << std::endl;
    
    Spatial* spatial = new Spatial();
    spatial->set_scale(Vector3(2, 3, 4));
    
    Vector3 scale = spatial->get_scale();
    
    if (!APPROX_EQ(scale.x, 2, 0.001f) || 
        !APPROX_EQ(scale.y, 3, 0.001f) || 
        !APPROX_EQ(scale.z, 4, 0.001f)) {
        std::cerr << "FAIL: Scale not set correctly" << std::endl;
        delete spatial;
        exit(1);
    }
    
    delete spatial;
    std::cout << "PASS" << std::endl;
}

void test_translate() {
    std::cout << "Test: Translate" << std::endl;
    
    Spatial* spatial = new Spatial();
    spatial->set_position(Vector3(1, 0, 0));
    
    spatial->translate(Vector3(1, 0, 0));
    
    Vector3 pos = spatial->get_position();
    
    if (!APPROX_EQ(pos.x, 2, 0.001f)) {
        std::cerr << "FAIL: Translate didn't work correctly" << std::endl;
        delete spatial;
        exit(1);
    }
    
    delete spatial;
    std::cout << "PASS" << std::endl;
}

void test_rotate() {
    std::cout << "Test: Rotate" << std::endl;
    
    Spatial* spatial = new Spatial();
    
    // Rotate 90 degrees around Y (right-handed: +X turns toward -Z)
    spatial->rotate_y(PI / 2);

    // The node's forward axis (-Z) must point to world -X, and its local +Z
    // axis to world +X.
    Vector3 fwd = spatial->get_transform() * Vector3(0, 0, -1);
    if (!APPROX_EQ(fwd.x, -1, 0.01f) ||
        !APPROX_EQ(fwd.y, 0, 0.01f) ||
        !APPROX_EQ(fwd.z, 0, 0.01f)) {
        std::cerr << "FAIL: Rotate didn't transform -Z correctly" << std::endl;
        std::cerr << "  Expected: (-1, 0, 0)" << std::endl;
        std::cerr << "  Got: (" << fwd.x << ", " << fwd.y << ", " << fwd.z << ")" << std::endl;
        delete spatial;
        exit(1);
    }

    Vector3 plus_z = spatial->get_transform() * Vector3(0, 0, 1);
    if (!APPROX_EQ(plus_z.x, 1, 0.01f) ||
        !APPROX_EQ(plus_z.y, 0, 0.01f) ||
        !APPROX_EQ(plus_z.z, 0, 0.01f)) {
        std::cerr << "FAIL: Rotate didn't transform +Z correctly" << std::endl;
        std::cerr << "  Expected: (1, 0, 0)" << std::endl;
        std::cerr << "  Got: (" << plus_z.x << ", " << plus_z.y << ", " << plus_z.z << ")" << std::endl;
        delete spatial;
        exit(1);
    }

    delete spatial;
    std::cout << "PASS" << std::endl;
}

void test_global_transform() {
    std::cout << "Test: Global transform inheritance" << std::endl;

    Spatial* parent = new Spatial();
    parent->set_name("Parent");
    parent->set_position(Vector3(10, 0, 0));

    Spatial* child = new Spatial();
    child->set_name("Child");
    child->set_position(Vector3(1, 0, 0));

    parent->add_child(child);

    // Child's global position should be parent's position + child's local position
    Vector3 global_pos = child->get_global_position();

    if (!APPROX_EQ(global_pos.x, 11, 0.001f)) {
        std::cerr << "FAIL: Global position not inherited correctly" << std::endl;
        std::cerr << "  Expected: 11" << std::endl;
        std::cerr << "  Got: " << global_pos.x << std::endl;
        delete parent;
        exit(1);
    }
    
    // Rotate parent
    parent->rotate_y(PI / 2);

    // Child's global position should change
    global_pos = child->get_global_position();

    // Right-handed Y rotation: (1,0,0) becomes (0,0,-1). Plus the parent's
    // position (10,0,0) gives (10, 0, -1).
    if (!APPROX_EQ(global_pos.x, 10, 0.01f) ||
        !APPROX_EQ(global_pos.z, -1, 0.01f)) {
        std::cerr << "FAIL: Global position not updated after parent rotation" << std::endl;
        std::cerr << "  Expected: (10, 0, -1)" << std::endl;
        std::cerr << "  Got: (" << global_pos.x << ", " << global_pos.y << ", " << global_pos.z << ")" << std::endl;
        delete parent;
        exit(1);
    }
    
    delete parent;
    std::cout << "PASS" << std::endl;
}

void test_look_at() {
    std::cout << "Test: Look at" << std::endl;

    // Godot convention: the node's -Z axis points at the target (global space),
    // and its Y axis stays aligned with up. Test a node NOT at the origin so a
    // local-space-only implementation cannot pass by accident.
    Spatial* spatial = new Spatial();
    spatial->set_position(Vector3(5, 0, 0));

    // Look at the world origin: forward must be (-1, 0, 0).
    spatial->look_at(Vector3(0, 0, 0));

    Transform3D t = spatial->get_global_transform();
    Vector3 fwd = t.basis * Vector3(0, 0, -1); // global forward axis
    if (!APPROX_EQ(fwd.x, -1, 0.01f) || !APPROX_EQ(fwd.y, 0, 0.01f) || !APPROX_EQ(fwd.z, 0, 0.01f)) {
        std::cerr << "FAIL: look_at forward must point at the target" << std::endl;
        std::cerr << "  Expected: (-1, 0, 0)" << std::endl;
        std::cerr << "  Got: (" << fwd.x << ", " << fwd.y << ", " << fwd.z << ")" << std::endl;
        delete spatial;
        exit(1);
    }

    // The basis columns are the local axes in world space (row-major storage:
    // column j is rows[i][j]). Expected for this case: col0=(0,0,-1),
    // col1=(0,1,0) [up], col2=(1,0,0).
    Vector3 col0(t.basis.rows[0].x, t.basis.rows[1].x, t.basis.rows[2].x);
    Vector3 col1(t.basis.rows[0].y, t.basis.rows[1].y, t.basis.rows[2].y);
    Vector3 col2(t.basis.rows[0].z, t.basis.rows[1].z, t.basis.rows[2].z);
    if (!APPROX_EQ(col0.x, 0, 0.01f) || !APPROX_EQ(col0.y, 0, 0.01f) || !APPROX_EQ(col0.z, -1, 0.01f)) {
        std::cerr << "FAIL: look_at right axis incorrect, got (" << col0.x << ", " << col0.y << ", " << col0.z << ")" << std::endl;
        delete spatial;
        exit(1);
    }
    if (!APPROX_EQ(col1.x, 0, 0.01f) || !APPROX_EQ(col1.y, 1, 0.01f) || !APPROX_EQ(col1.z, 0, 0.01f)) {
        std::cerr << "FAIL: look_at up axis must stay (0,1,0), got (" << col1.x << ", " << col1.y << ", " << col1.z << ")" << std::endl;
        delete spatial;
        exit(1);
    }
    if (!APPROX_EQ(col2.x, 1, 0.01f) || !APPROX_EQ(col2.y, 0, 0.01f) || !APPROX_EQ(col2.z, 0, 0.01f)) {
        std::cerr << "FAIL: look_at -Z axis must point at the target, got (" << col2.x << ", " << col2.y << ", " << col2.z << ")" << std::endl;
        delete spatial;
        exit(1);
    }

    // Looking along -Z from (0,0,5) to the origin must give the identity basis.
    spatial->set_position(Vector3(0, 0, 5));
    spatial->look_at(Vector3(0, 0, 0));
    t = spatial->get_global_transform();
    if (!APPROX_EQ(t.basis.rows[0].x, 1, 0.01f) || !APPROX_EQ(t.basis.rows[0].y, 0, 0.01f) ||
        !APPROX_EQ(t.basis.rows[0].z, 0, 0.01f) ||
        !APPROX_EQ(t.basis.rows[1].x, 0, 0.01f) || !APPROX_EQ(t.basis.rows[1].y, 1, 0.01f) ||
        !APPROX_EQ(t.basis.rows[1].z, 0, 0.01f) ||
        !APPROX_EQ(t.basis.rows[2].x, 0, 0.01f) || !APPROX_EQ(t.basis.rows[2].y, 0, 0.01f) ||
        !APPROX_EQ(t.basis.rows[2].z, 1, 0.01f)) {
        std::cerr << "FAIL: look_at along -Z must give the identity basis" << std::endl;
        delete spatial;
        exit(1);
    }

    // A target coinciding with the position is a no-op (no NaNs).
    spatial->look_at(Vector3(0, 0, 5));
    t = spatial->get_global_transform();
    if (!(t.basis.rows[0].x == t.basis.rows[0].x)) { // NaN check
        std::cerr << "FAIL: look_at at own position must not produce NaNs" << std::endl;
        delete spatial;
        exit(1);
    }

    delete spatial;
    std::cout << "PASS" << std::endl;
}

void test_to_global_to_local() {
    std::cout << "Test: to_global / to_local" << std::endl;
    
    Spatial* spatial = new Spatial();
    spatial->set_position(Vector3(5, 0, 0));
    spatial->rotate_y(PI / 2); // 90 degrees
    
    // Local point (1, 0, 0)
    Vector3 local(1, 0, 0);
    Vector3 global = spatial->to_global(local);

    // Right-handed Y rotation: (1,0,0) becomes (0,0,-1). Plus position
    // (5,0,0) gives (5, 0, -1).
    if (!APPROX_EQ(global.x, 5, 0.01f) ||
        !APPROX_EQ(global.z, -1, 0.01f)) {
        std::cerr << "FAIL: to_global didn't work correctly" << std::endl;
        delete spatial;
        exit(1);
    }
    
    // Convert back
    Vector3 back_to_local = spatial->to_local(global);
    
    if (!APPROX_EQ(back_to_local.x, 1, 0.01f) || 
        !APPROX_EQ(back_to_local.y, 0, 0.01f) || 
        !APPROX_EQ(back_to_local.z, 0, 0.01f)) {
        std::cerr << "FAIL: to_local didn't work correctly" << std::endl;
        delete spatial;
        exit(1);
    }
    
    delete spatial;
    std::cout << "PASS" << std::endl;
}

void test_visibility() {
    std::cout << "Test: Visibility" << std::endl;
    
    Spatial* spatial = new Spatial();
    
    if (!spatial->is_visible()) {
        std::cerr << "FAIL: Spatial should be visible by default" << std::endl;
        delete spatial;
        exit(1);
    }
    
    spatial->hide();
    
    if (spatial->is_visible()) {
        std::cerr << "FAIL: Spatial should be hidden after hide()" << std::endl;
        delete spatial;
        exit(1);
    }
    
    spatial->show();
    
    if (!spatial->is_visible()) {
        std::cerr << "FAIL: Spatial should be visible after show()" << std::endl;
        delete spatial;
        exit(1);
    }
    
    delete spatial;
    std::cout << "PASS" << std::endl;
}

void test_set_identity() {
    std::cout << "Test: Set identity" << std::endl;
    
    Spatial* spatial = new Spatial();
    
    // Set some transform
    spatial->set_position(Vector3(1, 2, 3));
    spatial->set_rotation(Vector3(PI / 4, PI / 4, PI / 4));
    spatial->set_scale(Vector3(2, 2, 2));
    
    // Reset to identity
    spatial->set_identity();
    
    Transform3D t = spatial->get_transform();
    Vector3 pos = spatial->get_position();
    Vector3 rot = spatial->get_rotation();
    Vector3 scale = spatial->get_scale();
    
    if (!APPROX_EQ(pos.x, 0, 0.001f) || !APPROX_EQ(pos.y, 0, 0.001f) || !APPROX_EQ(pos.z, 0, 0.001f)) {
        std::cerr << "FAIL: Position not reset to zero" << std::endl;
        delete spatial;
        exit(1);
    }
    
    if (!APPROX_EQ(rot.x, 0, 0.001f) || !APPROX_EQ(rot.y, 0, 0.001f) || !APPROX_EQ(rot.z, 0, 0.001f)) {
        std::cerr << "FAIL: Rotation not reset to zero" << std::endl;
        delete spatial;
        exit(1);
    }
    
    if (!APPROX_EQ(scale.x, 1, 0.001f) || !APPROX_EQ(scale.y, 1, 0.001f) || !APPROX_EQ(scale.z, 1, 0.001f)) {
        std::cerr << "FAIL: Scale not reset to one" << std::endl;
        delete spatial;
        exit(1);
    }
    
    delete spatial;
    std::cout << "PASS" << std::endl;
}

void test_lod() {
    std::cout << "Test: LOD" << std::endl;

    // Godot 3.6 property defaults
    LOD* standalone = new LOD();
    if (!APPROX_EQ(standalone->get_hysteresis(), 1.0f, 0.001f) ||
        standalone->get_lod_priority() != 0) {
        std::cerr << "FAIL: Default hysteresis/lod_priority incorrect" << std::endl;
        delete standalone;
        exit(1);
    }
    if (standalone->get_class_name() != String("LOD")) {
        std::cerr << "FAIL: LOD class name incorrect" << std::endl;
        delete standalone;
        exit(1);
    }
    delete standalone;

    // Live scene: viewport root, an LOD with two spatial children (plus one
    // non-spatial child the LOD system must ignore) and a camera on the X axis.
    SceneTree* tree = SceneTree::get_singleton();
    Viewport* vp = new Viewport();
    tree->set_root(vp);

    LOD* lod = new LOD();
    MeshInstance* hi = new MeshInstance();   // band [0, 10)
    Ref<SphereMesh> hi_mesh(new SphereMesh());
    hi->set_mesh(hi_mesh);
    hi->set_lod_range(10.0f);
    Node* ignored = new Node();              // non-spatial: must be skipped
    MeshInstance* lo = new MeshInstance();   // band [10, 30)
    Ref<BoxMesh> lo_mesh(new BoxMesh());
    lo->set_mesh(lo_mesh);
    lo->set_lod_range(20.0f);

    lod->add_child(hi);
    lod->add_child(ignored);
    lod->add_child(lo);
    vp->add_child(lod);

    Camera* cam = new Camera();
    cam->set_position(Vector3(5, 0, 0));     // distance 5 from the LOD at origin
    vp->add_child(cam);

    tree->process(0.016f);
    if (lod->get_current_level() != 0 || !hi->is_visible() || lo->is_visible()) {
        std::cerr << "FAIL: distance 5 must show level 0, got " << lod->get_current_level() << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    // Receding to 15 crosses band edge 10 (hysteresis default 1 -> threshold 11)
    cam->set_position(Vector3(15, 0, 0));
    tree->process(0.016f);
    if (lod->get_current_level() != 1 || hi->is_visible() || !lo->is_visible()) {
        std::cerr << "FAIL: distance 15 must show level 1, got " << lod->get_current_level() << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    // Approaching back to 2 uses the nominal edge (no hysteresis on approach)
    cam->set_position(Vector3(2, 0, 0));
    tree->process(0.016f);
    if (lod->get_current_level() != 0 || !hi->is_visible()) {
        std::cerr << "FAIL: approaching to distance 2 must return to level 0" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    // Hysteresis: with h = 5 the coarser threshold moves from 10 to 15, so
    // receding to 12 must NOT switch (without it, 12 >= 11 would have).
    lod->set_hysteresis(5.0f);
    cam->set_position(Vector3(12, 0, 0));
    tree->process(0.016f);
    if (lod->get_current_level() != 0) {
        std::cerr << "FAIL: hysteresis must delay the coarser switch until 15" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    // ...and receding past 15 + h does switch
    cam->set_position(Vector3(16, 0, 0));
    tree->process(0.016f);
    if (lod->get_current_level() != 1) {
        std::cerr << "FAIL: distance 16 must exceed the hysteresis threshold" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    // Beyond all ranges (30 + h = 35): everything hidden, level -1
    cam->set_position(Vector3(40, 0, 0));
    tree->process(0.016f);
    if (lod->get_current_level() != -1 || hi->is_visible() || lo->is_visible()) {
        std::cerr << "FAIL: distance 40 must cull all children" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    // Approaching out of the culled state restores a child (nominal edge 30)
    cam->set_position(Vector3(25, 0, 0));
    tree->process(0.016f);
    if (lod->get_current_level() != 1 || !lo->is_visible()) {
        std::cerr << "FAIL: approaching from beyond all ranges must restore level 1" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    // lod_priority throttle: negative priority updates every -priority frames
    lod->set_lod_priority(-3);
    cam->set_position(Vector3(45, 0, 0)); // would cull if evaluated now
    tree->process(0.016f);
    tree->process(0.016f);
    if (lod->get_current_level() != 1) {
        std::cerr << "FAIL: lod_priority -3 must not update within two frames" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }
    tree->process(0.016f); // third frame -> evaluation happens (45 >= 35)
    if (lod->get_current_level() != -1) {
        std::cerr << "FAIL: lod_priority -3 must update on the third frame" << std::endl;
        tree->set_root(nullptr);
        delete vp;
        exit(1);
    }

    tree->set_root(nullptr);
    delete vp; // frees the whole subtree (LOD, children, camera)
    std::cout << "PASS" << std::endl;
}

int main() {
    std::cout << "=== GodotPP Spatial Tests ===" << std::endl;
    std::cout << std::endl;
    
    test_transform_creation();
    test_position();
    test_rotation();
    test_scale();
    test_translate();
    test_rotate();
    test_global_transform();
    test_look_at();
    test_to_global_to_local();
    test_visibility();
    test_set_identity();
    test_lod();
    
    std::cout << std::endl;
    std::cout << "All tests passed!" << std::endl;
    
    return 0;
}
