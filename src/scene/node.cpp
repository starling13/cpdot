#include "godotpp/scene/node.hpp"
#include "godotpp/scene/spatial.hpp"
#include <functional>

namespace godot {

// NodePath implementation
String NodePath::string() const {
    if (names.is_empty()) return String("");
    String result;
    for (const auto& n : names) {
        if (!result.is_empty()) result += "/";
        result += n;
    }
    return result;
}

void NodePath::parse(const String& p_path) {
    names.clear();
    if (p_path.is_empty()) return;
    
    String current;
    for (size_t i = 0; i < p_path.length(); ++i) {
        if (p_path[i] == '/') {
            if (!current.is_empty()) {
                names.push_back(current);
                current.clear();
            }
        } else {
            current += p_path[i];
        }
    }
    if (!current.is_empty()) {
        names.push_back(current);
    }
}

// Node implementation
Node::Node() {
}

Node::~Node() {
    // Remove from parent if still attached
    if (parent) {
        parent->_remove_child(this);
    }
    
    // Free all children
    while (!children.is_empty()) {
        Node* child = children.front();
        children.pop_front();
        delete child;
    }
}

void Node::set_name(const String& p_name) {
    name = p_name;
    _update_path();
}

void Node::add_child(Node* p_child, bool p_force_readable_name) {
    if (!p_child) return;
    
    // Check if child already has a parent
    if (p_child->parent) {
        // Remove from current parent
        p_child->parent->remove_child(p_child);
    }
    
    _add_child(p_child, p_force_readable_name);
}

void Node::_add_child(Node* p_child, bool p_force_readable_name) {
    // Set parent and tree membership (flag + back-pointer) for the child and
    // all its descendants. A node may be added to the tree while already
    // carrying pre-attached children (added before the parent entered the
    // tree); those descendants must inherit the parent's tree membership.
    p_child->parent = this;
    _set_inside_tree_recursive(p_child, inside_tree);

    // Generate readable name if requested
    if (p_force_readable_name && !p_child->name.is_empty()) {
        int counter = 1;
        String base_name = p_child->name;
        String new_name;
        do {
            new_name = base_name + "_" + String::num_int64(counter++);
        } while (find_node(new_name, true, false));
        p_child->name = new_name;
    }

    // Add to children list
    children.push_back(p_child);

    // If we're in the tree, propagate enter tree notification
    if (inside_tree) {
        p_child->_propagate_notification(NOTIFICATION_ENTER_TREE, true);
        p_child->_propagate_notification(NOTIFICATION_READY, true);
        p_child->ready = true;
    }
    
    // If child is a Spatial, mark its global transform as dirty
    Spatial* spatial_child = dynamic_cast<Spatial*>(p_child);
    if (spatial_child) {
        spatial_child->global_transform_dirty = true;
    }
}

void Node::remove_child(Node* p_child) {
    if (!p_child || p_child->parent != this) return;
    
    _remove_child(p_child);
}

void Node::_remove_child(Node* p_child) {
    // Remove from children list
    for (auto it = children.begin(); it != children.end(); ++it) {
        if (*it == p_child) {
            children.erase(it);
            break;
        }
    }
    
    // Clear parent reference
    p_child->parent = nullptr;
    
    // If we're in the tree, propagate exit tree notification
    if (inside_tree) {
        p_child->_propagate_notification(NOTIFICATION_EXIT_TREE, true);
        // Recursively mark the child and all descendants as out of the tree.
        _set_inside_tree_recursive(p_child, false);
        p_child->ready = false;
    }
}

Node* Node::get_child(int p_index) const {
    int idx = 0;
    for (auto& child : children) {
        if (idx++ == p_index) {
            return child;
        }
    }
    return nullptr;
}

Node* Node::find_node(const String& p_mask, bool p_recursive, bool p_owned) const {
    if (p_mask.is_empty()) return nullptr;
    
    // Check children
    for (auto& child : children) {
        if (child->name == p_mask || p_mask == "*") {
            return child;
        }
        
        if (p_recursive) {
            Node* found = child->find_node(p_mask, true, p_owned);
            if (found) return found;
        }
    }
    
    return nullptr;
}

Node* Node::find_parent(const String& p_mask) const {
    Node* current = parent;
    while (current) {
        if (current->name == p_mask || p_mask == "*") {
            return current;
        }
        current = current->parent;
    }
    return nullptr;
}

NodePath Node::get_path() const {
    if (!parent) {
        return NodePath(name);
    }
    
    String path = parent->get_path().string() + "/" + name;
    return NodePath(path);
}

NodePath Node::get_path_to(Node* p_node) const {
    if (!p_node) return NodePath();
    
    // Check if p_node is a descendant
    Node* current = p_node;
    List<Node*> path_nodes;
    
    while (current && current != this) {
        path_nodes.push_front(current);
        current = current->parent;
    }
    
    if (current != this) {
        return NodePath(); // Not a descendant
    }
    
    String path = ".";
    for (auto& node : path_nodes) {
        path += "/" + node->name;
    }
    
    return NodePath(path);
}

void Node::set_owner(Node* p_owner) {
    owner = p_owner;
}

void Node::add_to_group(const String& p_group, bool p_persistent) {
    groups.insert(p_group);
}

void Node::remove_from_group(const String& p_group) {
    groups.erase(p_group);
}

bool Node::is_in_group(const String& p_group) const {
    return groups.has(p_group);
}

void Node::set_process(bool p_enable) {
    process_internal = p_enable;
}

void Node::set_process_priority(int p_priority) {
    process_priority = p_priority;
}

void Node::set_physics_process(bool p_enable) {
    physics_process_internal = p_enable;
}

void Node::set_pause_mode(ProcessMode p_mode) {
    pause_mode = p_mode;
}

void Node::queue_free() {
    if (tree && !queued_for_free) {
        queued_for_free = true;
        tree->queue_node_for_free(this); // Processed at end of frame
    } else if (!tree) {
        // No tree, delete immediately
        delete this;
    }
}

void Node::_enter_tree() {
    // Override in derived classes
}

void Node::_exit_tree() {
    // Override in derived classes
}

void Node::_ready() {
    // Override in derived classes
}

void Node::_process(float p_delta) {
    // Override in derived classes
}

void Node::_physics_process(float p_delta) {
    // Override in derived classes
}

void Node::_input(const SDLWindow::InputState& p_input) {
    (void)p_input;
    // Override in derived classes
}

void Node::_unhandled_input(const SDLWindow::InputState& p_input) {
    (void)p_input;
    // Override in derived classes
}

void Node::_unhandled_key_input(const SDLWindow::InputState& p_input) {
    (void)p_input;
    // Override in derived classes
}

void Node::set_tree(SceneTree* p_tree) {
    tree = p_tree;
    inside_tree = true;
    
    // Propagate enter tree notification
    _propagate_notification(NOTIFICATION_ENTER_TREE, true);
    _propagate_notification(NOTIFICATION_READY, true);
    ready = true;
}

void Node::process(float p_delta) {
    if (process_internal) {
        process_delta_time = p_delta;
        _process(p_delta);
    }

    // Process children
    for (auto& child : children) {
        child->process(p_delta);
    }
}

void Node::physics_process(float p_delta) {
    if (physics_process_internal) {
        physics_process_delta_time = p_delta;
        _physics_process(p_delta);
    }

    // Process children
    for (auto& child : children) {
        child->physics_process(p_delta);
    }
}

void Node::notification(int p_what) {
    switch (p_what) {
        case NOTIFICATION_ENTER_TREE:
            _enter_tree();
            break;
        case NOTIFICATION_EXIT_TREE:
            _exit_tree();
            break;
        case NOTIFICATION_READY:
            _ready();
            break;
        default:
            break;
    }
}

void Node::_propagate_notification(int p_what, bool p_recursive) {
    notification(p_what);
    
    if (p_recursive) {
        for (auto& child : children) {
            child->_propagate_notification(p_what, true);
        }
    }
}

void Node::_update_path() {
    // Update path for all descendants
    // In a full implementation, this would notify all nodes of path change
}

// Recursively set tree membership for a node and all its descendants: both the
// inside_tree flag AND the SceneTree back-pointer. Needed because a node can be
// added to the tree while already carrying pre-attached children (added to it
// before the parent entered the tree); those descendants must inherit the
// parent's tree membership. The two states must stay in sync: queue_free()
// defers only when the back-pointer is set, so a flag without a pointer would
// make it delete immediately instead of at end of frame.
void Node::_set_inside_tree_recursive(Node* p_node, bool p_value) {
    p_node->inside_tree = p_value;
    p_node->tree = p_value ? tree : nullptr; // 'tree' is the caller's (parent's) pointer
    for (auto& child : p_node->children) {
        _set_inside_tree_recursive(child, p_value);
    }
}

// SceneTree implementation
SceneTree* SceneTree::singleton = nullptr;
SceneTree* SceneTree::active_tree_ = nullptr;

SceneTree::SceneTree() {
}

void SceneTree::set_active_tree(SceneTree* p_tree) {
    active_tree_ = p_tree;
}

SceneTree* SceneTree::get_active_tree() {
    return active_tree_;
}

SceneTree* SceneTree::get_singleton() {
    // A running Engine registers its own tree as the active one so app code
    // and the engine share a single scene. Without an active tree (tests,
    // standalone use) fall back to the lazily created standalone instance.
    if (active_tree_) {
        return active_tree_;
    }
    if (!singleton) {
        singleton = new SceneTree();
    }
    return singleton;
}

SceneTree::~SceneTree() {
    _process_queued_frees();
    if (root) {
        delete root; // Node's destructor frees the whole subtree
    }
}

void SceneTree::set_root(Node* p_root) {
    if (root) {
        // Propagate exit tree notification before removing
        root->_propagate_notification(Node::NOTIFICATION_EXIT_TREE, true);
        root->inside_tree = false;
        root->ready = false;
        root->tree = nullptr;
    }

    root = p_root;
    if (root) {
        root->tree = this;
        root->inside_tree = true;
        // Propagate notifications when entering tree
        root->_propagate_notification(Node::NOTIFICATION_ENTER_TREE, true);
        root->_propagate_notification(Node::NOTIFICATION_READY, true);
        root->ready = true;
    }
}

void SceneTree::process(float p_delta) {
    if (root) {
        root->process(p_delta);
    }
}

void SceneTree::physics_process(float p_delta) {
    if (root) {
        root->physics_process(p_delta);
    }
}

void SceneTree::set_pause(bool p_paused) {
    paused = p_paused;

    if (root) {
        root->_propagate_notification(paused ? Node::NOTIFICATION_PAUSED : Node::NOTIFICATION_UNPAUSED, true);
    }
}

// Depth-first walk calling _input() then _unhandled_input() on every node.
static void dispatch_input_recursive(Node* p_node, const SDLWindow::InputState& p_input) {
    p_node->_input(p_input);
    p_node->_unhandled_input(p_input);
    for (const Node* child : p_node->get_children()) {
        dispatch_input_recursive(const_cast<Node*>(child), p_input);
    }
}

void SceneTree::dispatch_input(const SDLWindow::InputState& p_input) {
    if (root) {
        dispatch_input_recursive(root, p_input);
    }
}

Node* SceneTree::get_node(const NodePath& p_path) const {
    if (!root || p_path.is_empty()) return nullptr;
    
    Node* current = root;
    String path = p_path.string();
    
    size_t pos = 0;
    while (pos < path.length()) {
        size_t slash = path.find('/', pos);
        String segment = (slash == ::std::string::npos) ? 
            path.substr(pos) : path.substr(pos, slash - pos);
        
        if (segment == ".") {
            // Current node
        } else if (segment == "..") {
            // Parent node
            current = current->get_parent();
        } else {
            current = current->find_node(segment, false, false);
        }
        
        if (!current) return nullptr;
        
        if (slash == ::std::string::npos) break;
        pos = slash + 1;
    }
    
    return current;
}

List<Node*> SceneTree::get_nodes_in_group(const String& p_group) const {
    List<Node*> result;
    
    // Helper function to collect nodes in group recursively
    std::function<void(Node*)> collect_helper = [&](Node* node) {
        if (node->is_in_group(p_group)) {
            result.push_back(node);
        }
        for (auto& child : node->get_children()) {
            collect_helper(child);
        }
    };
    
    if (root) {
        collect_helper(root);
    }
    
    return result;
}

void SceneTree::queue_node_for_free(Node* p_node) {
    // Callers (Node::queue_free) guarantee the node is not already queued
    if (p_node) {
        queued_for_free.push_back(p_node);
    }
}

void SceneTree::_process_queued_frees() {
    while (!queued_for_free.is_empty()) {
        Node* node = queued_for_free.front();
        queued_for_free.pop_front();
        // Unlink from parent first so no dangling pointer survives the delete
        if (node->parent) {
            node->parent->_remove_child(node);
        }
        delete node;
    }
}

} // namespace godot
