#include "godotpp/scene/viewport.hpp"
#include "godotpp/scene/camera.hpp"
#include "godotpp/scene/mesh_instance.hpp"
#include "godotpp/scene/light.hpp"
#include "godotpp/scene/texture.hpp"

#include <vector>

namespace godot {

// Preorder search: the first Camera encountered in child order wins
static const Camera* find_camera_in(const Node* p_node) {
    for (const auto& child : p_node->get_children()) {
        const Camera* camera = dynamic_cast<const Camera*>(child);
        if (camera) {
            return camera;
        }
        const Camera* found = find_camera_in(child);
        if (found) {
            return found;
        }
    }
    return nullptr;
}

// Collect all lights in the subtree (preorder), converting each to a LightInfo.
static void collect_lights(const Node* p_node, std::vector<LightInfo>& p_out) {
    const Light* light = dynamic_cast<const Light*>(p_node);
    if (light && light->is_inside_tree()) {
        p_out.push_back(light->to_light_info());
    }
    for (const auto& child : p_node->get_children()) {
        collect_lights(child, p_out);
    }
}

Viewport::Viewport() : renderer(nullptr), current_camera(nullptr) {
}

void Viewport::attach_renderer(std::unique_ptr<Renderer> p_renderer) {
    renderer = std::move(p_renderer);
}

Error Viewport::initialize_rendering(int p_width, int p_height) {
    if (!renderer) {
        return ERR_UNCONFIGURED;
    }
    viewport_width = p_width;
    viewport_height = p_height;
    return renderer->initialize();
}

void Viewport::update_viewport_size(int p_width, int p_height) {
    if (p_width > 0 && p_height > 0) {
        viewport_width = p_width;
        viewport_height = p_height;
    }
}

void Viewport::set_camera(Camera* p_camera) {
    current_camera = p_camera;
}

Camera* Viewport::get_camera() const {
    if (current_camera && current_camera->is_inside_tree()) {
        return current_camera;
    }

    // First Camera in this viewport's subtree, in child order. get_camera() is
    // const only with respect to the Viewport itself; the scene nodes are not
    // const objects, so dropping the const view at the boundary is safe.
    return const_cast<Camera*>(find_camera_in(this));
}

void Viewport::collect_mesh_instances(Node* p_node, std::vector<MeshInstance*>& p_out) {
    MeshInstance* instance = dynamic_cast<MeshInstance*>(p_node);
    if (instance && instance->is_visible_in_tree() && !instance->get_mesh().is_null()) {
        p_out.push_back(instance);
    }

    for (const auto& child : p_node->get_children()) {
        collect_mesh_instances(child, p_out);
    }
}

void Viewport::render_frame() {
    if (!renderer || !inside_tree) {
        return;
    }

    renderer->begin_frame(viewport_width, viewport_height, clear_color);

    // Collect and apply the scene's lights (once per frame, before drawing).
    std::vector<LightInfo> lights;
    collect_lights(this, lights);
    renderer->set_lights(lights);

    Camera* camera = get_camera();
    if (camera && camera->is_inside_tree()) {
        float aspect = 1.0f;
        if (viewport_height > 0) {
            aspect = static_cast<float>(viewport_width) / static_cast<float>(viewport_height);
        }

        // clip = Projection * View * Model  ->  uniform gets Projection * View
        Matrix view_proj = camera->get_projection_matrix(aspect) *
                           Matrix::from_transform(camera->get_view_transform());
        renderer->set_view_projection_matrix(view_proj);

        std::vector<MeshInstance*> instances;
        collect_mesh_instances(this, instances);

        // Camera world position for the shader's view direction (specular highlights).
        renderer->set_view_position(camera->get_global_position());

        for (auto& instance : instances) {
            // The instance's material/texture are the fallbacks: surfaces that
            // carry their own (ArrayMesh, e.g. from an OBJ import) use those
            // instead - the renderer resolves this per surface.
            renderer->draw_mesh(instance->get_mesh().get_ptr(),
                                instance->get_global_transform(),
                                instance->get_surface_material().get_ptr(),
                                instance->get_texture().get_ptr());
        }
    }
}

} // namespace godot
