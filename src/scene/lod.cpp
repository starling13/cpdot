#include "godotpp/scene/lod.hpp"
#include "godotpp/scene/camera.hpp"
#include "godotpp/scene/viewport.hpp"

#include <vector>

namespace godot {

// The feeding viewport is the nearest Viewport ancestor. In this engine every
// scene tree has exactly one root viewport (as in Godot's SubViewports), so a
// node always belongs to a single camera's world.
static Viewport* find_feeding_viewport(const Node* p_node) {
    const Node* n = p_node;
    while (n) {
        const Viewport* vp = dynamic_cast<const Viewport*>(n);
        if (vp) {
            return const_cast<Viewport*>(vp);
        }
        n = n->get_parent();
    }
    return nullptr;
}

LOD::LOD() {
    // LOD must track the camera continuously; lod_priority throttles inside _process.
    set_process(true);
}

void LOD::set_hysteresis(float p_value) {
    hysteresis = p_value;
}

void LOD::set_lod_priority(int p_priority) {
    lod_priority = p_priority;
}

int LOD::get_current_level() const {
    // Count the spatial children to map state n ("culled") onto -1.
    int spatial_count = 0;
    for (const auto& child : get_children()) {
        if (dynamic_cast<Spatial*>(child)) {
            ++spatial_count;
        }
    }
    if (current_state < 0 || current_state > spatial_count) {
        return -1;
    }
    return current_state >= spatial_count ? -1 : current_state;
}

void LOD::_process(float p_delta) {
    (void)p_delta;
    if (!is_inside_tree()) {
        return;
    }

    // Throttle by lod_priority ("higher priorities will update faster, but use
    // more CPU"): 0 = every frame, negative values slow the updates down.
    int interval = lod_priority < 0 ? -lod_priority : 1;
    ++frames_since_update;
    if (frames_since_update % interval != 0) {
        return;
    }
    frames_since_update = 0;

    Viewport* viewport = find_feeding_viewport(this);
    Camera* camera = viewport ? viewport->get_camera() : nullptr;
    if (!camera || !camera->is_inside_tree()) {
        return;
    }

    float dist = (get_global_position() - camera->get_global_position()).length();

    // Cumulative band edges over the spatial children, in child order:
    // child i occupies [edges[i], edges[i + 1]). Non-spatial children are
    // ignored by the LOD system and take no space.
    std::vector<float> edges;
    edges.push_back(0.0f);
    for (const auto& child : get_children()) {
        const Spatial* sc = dynamic_cast<const Spatial*>(child);
        if (!sc) {
            continue;
        }
        float range = sc->get_lod_range();
        if (range < 0.0f) {
            range = 0.0f;
        }
        edges.push_back(edges.back() + range);
    }

    // The set of children changed since the last evaluation - re-evaluate from
    // scratch instead of trusting stale state.
    if (current_state < 0 || current_state > static_cast<int>(edges.size()) - 1) {
        has_valid_state = false;
    }

    _evaluate(edges, dist);
}

void LOD::_evaluate(const std::vector<float>& p_band_edges, float p_distance) {
    const int n = static_cast<int>(p_band_edges.size()) - 1; // number of spatial children
    if (n <= 0) {
        current_state = 0; // == "culled" state for zero children
        return;
    }

    if (!has_valid_state || current_state < 0 || current_state > n) {
        // Cold start: nominal band search, no hysteresis to protect yet.
        int level = n;
        for (int i = 0; i < n; ++i) {
            if (p_distance < p_band_edges[i + 1]) {
                level = i;
                break;
            }
        }
        current_state = level;
    } else {
        // Stateful transitions, so hysteresis can only delay switching to a
        // COARSER level (the documented flicker case) and never yank the node
        // back to a finer one:
        //   - coarser step needs  distance >= band_end + hysteresis;
        //   - finer step uses the nominal edge: distance < band_start.
        bool changed = true;
        while (changed) {
            changed = false;
            if (current_state + 1 <= n &&
                p_distance >= p_band_edges[current_state + 1] + hysteresis) {
                ++current_state; // to the next coarser child, or past all -> culled
                changed = true;
            } else if (current_state > 0 &&
                       p_distance < p_band_edges[current_state]) {
                --current_state; // back to the finer child (also out of "culled")
                changed = true;
            }
        }
    }

    has_valid_state = true;

    // Show exactly one spatial child (or none when past all ranges).
    int shown = 0;
    for (const auto& child : get_children()) {
        Spatial* sc = dynamic_cast<Spatial*>(child);
        if (!sc) {
            continue;
        }
        sc->set_visible(shown == current_state);
        ++shown;
    }
}

} // namespace godot
