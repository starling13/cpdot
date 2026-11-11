#ifndef GODOTPP_LOD_HPP
#define GODOTPP_LOD_HPP

#include "godotpp/scene/spatial.hpp"

namespace godot {

// LOD - discrete level of detail (Godot 3.6: scene/3d/lod.h)
//
// Automatically shows/hides Spatial children depending on the distance from
// the camera to this node; child nodes that don't inherit from Spatial are
// ignored by the LOD system (Godot docs).
//
// The spatial children occupy cumulative distance bands in order: a first
// child with range 2 is shown from distance 0 to 2, a second child with range
// 5 from 2 to 7, and so on. Each band's width comes from the child's own
// Spatial::lod_range property (default 10). Beyond the sum of all ranges no
// child is shown. Exactly one child is visible at any distance - discrete LOD.
class LOD : public Spatial {
public:
    LOD();

    String get_class_name() const override { return "LOD"; }

    // To prevent flickering at borders, this distance is added to the threshold
    // distances while the node moves away from the camera (Godot default 1.0).
    void set_hysteresis(float p_value);
    float get_hysteresis() const { return hysteresis; }

    // Determines the rate at which level of detail is updated: higher
    // priorities update faster, but use more CPU (Godot default 0 = every
    // processed frame). Negative values throttle to one update per -value frames.
    void set_lod_priority(int p_priority);
    int get_lod_priority() const { return lod_priority; }

    // Index of the spatial child currently shown, or -1 if all are hidden.
    int get_current_level() const;

protected:
    void _process(float p_delta) override;

private:
    float hysteresis{1.0f};
    int lod_priority{0};

    // Internal state: the band currently shown (0..n-1), or n = "beyond all
    // ranges" (everything hidden). -1 = not evaluated yet / no children.
    int current_state{-1};
    bool has_valid_state{false};
    int frames_since_update{0};

    void _evaluate(const std::vector<float>& p_band_edges, float p_distance);
};

} // namespace godot

#endif // GODOTPP_LOD_HPP
