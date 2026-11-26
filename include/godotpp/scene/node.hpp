#ifndef GODOTPP_NODE_HPP
#define GODOTPP_NODE_HPP

#include "godotpp/core/object.hpp"
#include "godotpp/containers/string.hpp"
#include "godotpp/containers/list.hpp"
#include "godotpp/containers/set.hpp"
#include "godotpp/render/sdl_window.hpp"
#include <memory>
#include <vector>

namespace godot {

// Forward declaration
class SceneTree;

// NodePath - path to a node in the scene tree
class NodePath {
public:
    NodePath() = default;
    explicit NodePath(const String& p_path) { parse(p_path); }
    
    String string() const;
    bool is_empty() const { return names.is_empty(); }
    
private:
    List<String> names;
    void parse(const String& p_path);
};

// Node - base class for all scene objects
class Node : public Object {
    friend class SceneTree; // Allow SceneTree to access protected members
public:
    // Process modes
    enum ProcessMode {
        PROCESS_MODE_INHERIT = 0,
        PROCESS_MODE_ALWAYS = 1,
        PROCESS_MODE_PAUSABLE = 2
    };

    // Notifications
    enum Notification {
        NOTIFICATION_ENTER_TREE = 100,
        NOTIFICATION_EXIT_TREE = 101,
        NOTIFICATION_READY = 102,
        NOTIFICATION_POST_ENTER_TREE = 103,
        NOTIFICATION_POST_EXIT_TREE = 104,
        NOTIFICATION_PAUSED = 105,
        NOTIFICATION_UNPAUSED = 106
    };

    // Constructors
    Node();
    virtual ~Node();

    // Get class name
    String get_class_name() const override { return String("Node"); }

    // Name
    void set_name(const String& p_name);
    String get_name() const { return name; }

    // Parent/children
    void add_child(Node* p_child, bool p_force_readable_name = false);
    void remove_child(Node* p_child);
    Node* get_parent() const { return parent; }
    const List<Node*>& get_children() const { return children; }
    Node* get_child(int p_index) const;
    int get_child_count() const { return static_cast<int>(children.size()); }
    
    // Find nodes
    Node* find_node(const String& p_mask, bool p_recursive = true, bool p_owned = true) const;
    Node* find_parent(const String& p_mask) const;
    
    // Node path
    NodePath get_path() const;
    NodePath get_path_to(Node* p_node) const;

    // Owner
    void set_owner(Node* p_owner);
    Node* get_owner() const { return owner; }

    // Groups
    void add_to_group(const String& p_group, bool p_persistent = false);
    void remove_from_group(const String& p_group);
    bool is_in_group(const String& p_group) const;
    const Set<String>& get_groups() const { return groups; }

    // Processing
    void set_process(bool p_enable);
    bool is_processing() const { return process_internal; }
    void set_process_priority(int p_priority);
    int get_process_priority() const { return process_priority; }
    
    void set_physics_process(bool p_enable);
    bool is_physics_processing() const { return physics_process_internal; }

    // Pause mode
    void set_pause_mode(ProcessMode p_mode);
    ProcessMode get_pause_mode() const { return pause_mode; }

    // Tree state
    bool is_inside_tree() const { return inside_tree; }
    bool is_ready() const { return ready; }

    // Queue free (deferred delete)
    void queue_free();

    // Process callbacks (override in derived classes)
    virtual void _enter_tree();
    virtual void _exit_tree();
    virtual void _ready();
    virtual void _process(float p_delta);
    virtual void _physics_process(float p_delta);

    // Input callbacks (override in derived classes). Dispatched by SceneTree::
    // dispatch_input() in the render loop, in node order. _input() runs for
    // every node; _unhandled_input() runs only for nodes that did not consume
    // the earlier _input() (simplified: both are called, override as needed).
    virtual void _input(const SDLWindow::InputState& p_input);
    virtual void _unhandled_input(const SDLWindow::InputState& p_input);

    // Internal - called by SceneTree
    void set_tree(SceneTree* p_tree);
    SceneTree* get_tree() const { return tree; }
    
    // Process nodes (called by SceneTree)
    void process(float p_delta);
    void physics_process(float p_delta);

    // Notification
    void notification(int p_what);

protected:
    String name;
    Node* parent{nullptr};
    List<Node*> children;
    Node* owner{nullptr};
    Set<String> groups;
    
    // Processing
    bool process_internal{false};
    bool physics_process_internal{false};
    int process_priority{0};
    ProcessMode pause_mode{PROCESS_MODE_INHERIT};
    
    // Tree state
    bool inside_tree{false};
    bool ready{false};
    bool queued_for_free{false};
    
    // SceneTree reference
    SceneTree* tree{nullptr};

private:
    void _add_child(Node* p_child, bool p_force_readable_name);
    void _remove_child(Node* p_child);
    void _propagate_notification(int p_what, bool p_recursive);
    void _update_path();
    void _set_inside_tree_recursive(Node* p_node, bool p_value);
};

// SceneTree - manages the active scene (Godot: scene/main/scene_tree.h).
// Like in Godot it is not a resource; the application owns the instance.
class SceneTree : public Object {
public:
    SceneTree();
    ~SceneTree() override;

    String get_class_name() const override { return "SceneTree"; }

    // The active tree for app code. Returns the tree a running Engine
    // registered via set_active_tree() while it is alive; without one (tests,
    // standalone use) falls back to a lazily created standalone instance that
    // is intentionally never deleted.
    static SceneTree* get_singleton();

    // Register the tree owned by a running Engine as THE active tree so
    // get_singleton() returns it instead of a separate standalone instance.
    // Pass nullptr to unregister (the Engine does this in its destructor).
    static void set_active_tree(SceneTree* p_tree);
    static SceneTree* get_active_tree();

    void set_root(Node* p_root);
    Node* get_root() const { return root; }
    
    void process(float p_delta);
    void physics_process(float p_delta);
    
    void set_pause(bool p_paused);
    bool is_paused() const { return paused; }

    // Find nodes in tree
    Node* get_node(const NodePath& p_path) const;
    List<Node*> get_nodes_in_group(const String& p_group) const;

    // Dispatch polled input to the scene, in node order (root first, then
    // depth-first children). Called by the Engine in the render loop.
    void dispatch_input(const SDLWindow::InputState& p_input);

    // Queue a node for deferred deletion (called by Node::queue_free())
    void queue_node_for_free(Node* p_node);

    // Process queued frees at the end of frame
    void _process_queued_frees();

private:
    static SceneTree* singleton;     // standalone fallback (never deleted)
    static SceneTree* active_tree_;  // registered by a running Engine, if any

    Node* root{nullptr};
    bool paused{false};
    List<Node*> queued_for_free;
};

} // namespace godot

#endif // GODOTPP_NODE_HPP
