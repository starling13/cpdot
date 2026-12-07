#include <iostream>
#include "godotpp/scene/node.hpp"

using namespace godot;

class TestNode : public Node {
public:
    String get_class_name() const override { return "TestNode"; }
    
    bool entered_tree{false};
    bool exited_tree{false};
    bool ready_called{false};
    
    void _enter_tree() override { entered_tree = true; }
    void _exit_tree() override { exited_tree = true; }
    void _ready() override { ready_called = true; }
};

void test_node_creation() {
    std::cout << "Test: Node creation" << std::endl;
    
    Node* node = new Node();
    node->set_name("TestNode");
    
    if (node->get_name() != "TestNode") {
        std::cerr << "FAIL: Name not set correctly" << std::endl;
        delete node;
        exit(1);
    }
    
    delete node;
    std::cout << "PASS" << std::endl;
}

void test_parent_child() {
    std::cout << "Test: Parent-child relationship" << std::endl;
    
    Node* parent = new Node();
    parent->set_name("Parent");
    
    Node* child = new Node();
    child->set_name("Child");
    
    parent->add_child(child);
    
    if (child->get_parent() != parent) {
        std::cerr << "FAIL: Parent not set correctly" << std::endl;
        delete parent;
        exit(1);
    }
    
    if (parent->get_child_count() != 1) {
        std::cerr << "FAIL: Child count incorrect" << std::endl;
        delete parent;
        exit(1);
    }
    
    if (parent->get_child(0) != child) {
        std::cerr << "FAIL: get_child returned wrong node" << std::endl;
        delete parent;
        exit(1);
    }
    
    delete parent; // This should also delete child
    std::cout << "PASS" << std::endl;
}

void test_node_path() {
    std::cout << "Test: Node path" << std::endl;
    
    Node* root = new Node();
    root->set_name("Root");
    
    Node* child = new Node();
    child->set_name("Child");
    root->add_child(child);
    
    Node* grandchild = new Node();
    grandchild->set_name("Grandchild");
    child->add_child(grandchild);
    
    String path = grandchild->get_path().string();
    if (path != "Root/Child/Grandchild") {
        std::cerr << "FAIL: Path incorrect: " << path.utf8() << std::endl;
        delete root;
        exit(1);
    }
    
    delete root;
    std::cout << "PASS" << std::endl;
}

void test_find_node() {
    std::cout << "Test: Find node" << std::endl;
    
    Node* root = new Node();
    root->set_name("Root");
    
    Node* child1 = new Node();
    child1->set_name("Child1");
    root->add_child(child1);
    
    Node* child2 = new Node();
    child2->set_name("Child2");
    root->add_child(child2);
    
    Node* found = root->find_node("Child1");
    if (found != child1) {
        std::cerr << "FAIL: find_node didn't find Child1" << std::endl;
        delete root;
        exit(1);
    }
    
    found = root->find_node("NonExistent");
    if (found != nullptr) {
        std::cerr << "FAIL: find_node found non-existent node" << std::endl;
        delete root;
        exit(1);
    }
    
    delete root;
    std::cout << "PASS" << std::endl;
}

void test_groups() {
    std::cout << "Test: Groups" << std::endl;
    
    Node* node = new Node();
    node->set_name("GroupedNode");
    
    node->add_to_group("group1");
    node->add_to_group("group2");
    
    if (!node->is_in_group("group1")) {
        std::cerr << "FAIL: is_in_group returned false for group1" << std::endl;
        delete node;
        exit(1);
    }
    
    if (!node->is_in_group("group2")) {
        std::cerr << "FAIL: is_in_group returned false for group2" << std::endl;
        delete node;
        exit(1);
    }
    
    if (node->is_in_group("nonexistent")) {
        std::cerr << "FAIL: is_in_group returned true for nonexistent group" << std::endl;
        delete node;
        exit(1);
    }
    
    node->remove_from_group("group1");
    if (node->is_in_group("group1")) {
        std::cerr << "FAIL: is_in_group returned true after removal" << std::endl;
        delete node;
        exit(1);
    }
    
    delete node;
    std::cout << "PASS" << std::endl;
}

void test_scene_tree() {
    std::cout << "Test: Scene tree notifications" << std::endl;
    
    SceneTree* tree = SceneTree::get_singleton();
    
    TestNode* node = new TestNode();
    node->set_name("TestNode");
    
    // Before adding to tree
    if (node->entered_tree || node->ready_called) {
        std::cerr << "FAIL: Notifications called before entering tree" << std::endl;
        delete node;
        exit(1);
    }
    
    // Add to tree
    tree->set_root(node);
    
    if (!node->entered_tree) {
        std::cerr << "FAIL: _enter_tree not called" << std::endl;
        tree->set_root(nullptr);
        delete node;
        exit(1);
    }
    
    if (!node->ready_called) {
        std::cerr << "FAIL: _ready not called" << std::endl;
        tree->set_root(nullptr);
        delete node;
        exit(1);
    }
    
    // Remove from tree
    tree->set_root(nullptr);
    
    if (!node->exited_tree) {
        std::cerr << "FAIL: _exit_tree not called" << std::endl;
        delete node;
        exit(1);
    }
    
    delete node;
    std::cout << "PASS" << std::endl;
}

void test_nested_tree() {
    std::cout << "Test: Nested tree notifications" << std::endl;
    
    SceneTree* tree = SceneTree::get_singleton();
    
    TestNode* root = new TestNode();
    root->set_name("Root");
    
    TestNode* child = new TestNode();
    child->set_name("Child");
    root->add_child(child);
    
    // Add to tree
    tree->set_root(root);
    
    if (!root->entered_tree || !child->entered_tree) {
        std::cerr << "FAIL: Not all nodes entered tree" << std::endl;
        tree->set_root(nullptr);
        delete root;
        exit(1);
    }
    
    if (!root->ready_called || !child->ready_called) {
        std::cerr << "FAIL: Not all nodes called _ready" << std::endl;
        tree->set_root(nullptr);
        delete root;
        exit(1);
    }
    
    tree->set_root(nullptr);
    delete root;
    std::cout << "PASS" << std::endl;
}

void test_queue_free_pre_attached_subtree() {
    std::cout << "Test: queue_free defers for pre-attached subtree" << std::endl;

    // Engine usage pattern: the scene is built first, then attached to the tree.
    SceneTree tree;
    Node* root = new Node();
    root->set_name("Root");
    tree.set_root(root); // caller keeps ownership (project convention)

    Node* a = new Node();
    a->set_name("A");
    Node* b = new Node();
    b->set_name("B");
    a->add_child(b); // pre-attached: b enters the tree only via a

    root->add_child(a);

    if (!b->is_inside_tree()) {
        std::cerr << "FAIL: pre-attached descendant must be inside the tree" << std::endl;
        exit(1);
    }

    // queue_free must defer until end of frame even for descendants attached
    // before their ancestor entered the tree (the SceneTree back-pointer has to
    // propagate recursively, not just to the direct child).
    b->queue_free();
    if (a->get_child_count() != 1) {
        std::cerr << "FAIL: queued node must stay attached until end of frame" << std::endl;
        exit(1);
    }

    tree._process_queued_frees();
    if (a->get_child_count() != 0) {
        std::cerr << "FAIL: queued node must be gone after the end-of-frame pass" << std::endl;
        exit(1);
    }

    std::cout << "PASS" << std::endl;
}

int main() {
    std::cout << "=== GodotPP Node Tests ===" << std::endl;
    std::cout << std::endl;

    test_node_creation();
    test_parent_child();
    test_node_path();
    test_find_node();
    test_groups();
    test_scene_tree();
    test_nested_tree();
    test_queue_free_pre_attached_subtree();
    
    std::cout << std::endl;
    std::cout << "All tests passed!" << std::endl;
    
    return 0;
}
