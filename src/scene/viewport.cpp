#include "godotpp/scene/viewport.hpp"
#include "godotpp/scene/camera.hpp"
#include "godotpp/scene/mesh_instance.hpp"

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

        for (auto& instance : instances) {
            Ref<Material> material = instance->get_surface_material();
            Color color = material.is_null() ? Color(0.5f, 0.5f, 0.5f, 1.0f) : material->get_albedo();
            renderer->draw_mesh(instance->get_mesh().get_ptr(),
                                instance->get_global_transform(),
                                color);
        }
    }
}

} // namespace godot
