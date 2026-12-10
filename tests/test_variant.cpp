// Variant tests (Godot 3.6 Variant: a type-erased value holder).
//
// Covers construction from every supported type, type checks, the as_* / to_*
// getters, the conversion operator, comparison, string() rendering, hashing,
// copy/assignment semantics, and object reference counting.

#include <iostream>
#include <cmath>

#include "godotpp/containers/variant.hpp"
#include "godotpp/core/refcounted.hpp"
#include "godotpp/core/math.hpp"

using namespace godot;

#define CHECK(cond, msg) \
    do { if (!(cond)) { std::cerr << "FAIL: " << msg << std::endl; exit(1); } } while (0)

// A minimal refcounted resource for testing object reference counting.
class MyResource : public RefCounted {
public:
    String get_class_name() const override { return "MyResource"; }
};

void test_construction_and_type_checks() {
    std::cout << "Test: Variant construction and type checks" << std::endl;

    Variant nil;
    CHECK(nil.is_nil(), "default is nil");

    Variant b(true);
    CHECK(b.is_bool() && !b.is_int(), "bool variant");

    Variant i(42);
    CHECK(i.is_int() && !i.is_float(), "int variant");

    Variant f(1.5f);
    CHECK(f.is_float(), "float variant");

    Variant d(2.5); // double folds into float
    CHECK(d.is_float(), "double -> float variant");

    Variant s("hello");
    CHECK(s.is_string(), "string variant");

    Variant cstr("world");
    CHECK(cstr.is_string() && cstr.as_string() == "world", "const char* variant");

    Variant v2(Vector2(1.0f, 2.0f));
    CHECK(v2.is_vector2(), "vector2 variant");

    Variant v3(Vector3(1.0f, 2.0f, 3.0f));
    CHECK(v3.is_vector3(), "vector3 variant");

    Variant q(Quaternion(0.0f, 0.0f, 0.0f, 1.0f));
    CHECK(q.is_quaternion(), "quaternion variant");

    Variant t(Transform3D::identity());
    CHECK(t.is_transform3d(), "transform3d variant");

    std::cout << "PASS" << std::endl;
}

void test_getters() {
    std::cout << "Test: Variant as_* / to_* getters" << std::endl;

    CHECK(Variant(true).as_bool(), "as_bool true");
    CHECK(!Variant(false).as_bool(), "as_bool false");
    CHECK(Variant(7).as_int() == 7, "as_int");
    CHECK(Variant(1.5f).as_float() == 1.5f, "as_float");
    CHECK(Variant("hi").as_string() == "hi", "as_string");

    CHECK(Variant(Vector2(3.0f, 4.0f)).as_vector2() == Vector2(3.0f, 4.0f), "as_vector2");
    CHECK(Variant(Vector3(1.0f, 2.0f, 3.0f)).as_vector3() == Vector3(1.0f, 2.0f, 3.0f), "as_vector3");
    Quaternion q = Variant(Quaternion(1.0f, 0.0f, 0.0f, 0.0f)).as_quaternion();
    CHECK(q.x == 1.0f && q.y == 0.0f && q.z == 0.0f && q.w == 0.0f, "as_quaternion");

    // as_* on a mismatched type returns the default for that type.
    CHECK(Variant(5).as_string() == String::empty(), "as_string on int is empty");
    CHECK(Variant(5).as_vector3() == Vector3(), "as_vector3 on int is zero");

    // to_* performs cross-type numeric conversion.
    CHECK(Variant(5.0f).to_int() == 5, "to_int from float");
    CHECK(Variant(3).to_float() == 3.0f, "to_float from int");
    CHECK(Variant(true).to_int() == 1, "to_int from bool");

    // Conversion operator to bool.
    CHECK((bool)Variant(true), "operator bool true");
    CHECK(!(bool)Variant(0), "operator bool int 0 is false");
    CHECK((bool)Variant(1), "operator bool int 1 is true");
    CHECK(!(bool)Variant(0.0f), "operator bool float 0 is false");

    std::cout << "PASS" << std::endl;
}

void test_comparison_and_string() {
    std::cout << "Test: Variant comparison and string()" << std::endl;

    CHECK(Variant(1) == Variant(1), "int equality");
    CHECK(Variant(1) != Variant(2), "int inequality");
    CHECK(Variant("a") == Variant("a"), "string equality");
    CHECK(Variant(1) != Variant(1.0f), "int != float (different types)");
    CHECK(Variant(1) < Variant(2), "int ordering");
    CHECK(Variant(1.0f) < Variant(2.0f), "float ordering");
    CHECK(Variant("a") < Variant("b"), "string ordering");

    CHECK(Variant(Variant(5)).string() == "5", "string() int");
    CHECK(Variant(true).string() == "true", "string() bool true");
    CHECK(Variant(false).string() == "false", "string() bool false");
    CHECK(Variant("hi").string() == "hi", "string() string");
    CHECK(Variant().string() == "Nil", "string() nil");

    std::cout << "PASS" << std::endl;
}

void test_copy_and_assignment() {
    std::cout << "Test: Variant copy and assignment" << std::endl;

    Variant a(42);
    Variant b = a;
    CHECK(b.is_int() && b.as_int() == 42, "copy preserves type/value");

    b = Variant("x"); // reassignment changes the type
    CHECK(b.is_string() && a.is_int(), "assignment changes type, original untouched");

    Variant c;
    c = a; // assign from int
    CHECK(c.is_int() && c.as_int() == 42, "assignment from int");

    // Move assignment.
    Variant d(Variant(9.5f));
    d = std::move(a);
    CHECK(d.is_int() && d.as_int() == 42, "move assignment");

    std::cout << "PASS" << std::endl;
}

void test_object_refcount() {
    std::cout << "Test: Variant object reference counting" << std::endl;

    MyResource* res = new MyResource();
    Variant v(res);
    CHECK(v.is_object(), "is_object");
    CHECK(v.as_object() == res, "as_object returns the same pointer");
    CHECK(res->get_reference_count() == 1, "variant holds one reference");

    Variant v2 = v; // copy
    CHECK(res->get_reference_count() == 2, "copy holds a reference");

    v2 = Variant(); // drop the copy
    CHECK(res->get_reference_count() == 1, "dropping the copy unrefs");

    v = Variant(); // drop the original -> refcount 0 -> deletes res
    // res is now deleted; do not touch it again.
    std::cout << "PASS" << std::endl;
}

void test_hash() {
    std::cout << "Test: Variant hash" << std::endl;

    CHECK(Variant(1).hash() == Variant(1).hash(), "equal ints hash equally");
    CHECK(Variant("a").hash() == Variant("a").hash(), "equal strings hash equally");
    CHECK(Variant(true).hash() == Variant(true).hash(), "equal bools hash equally");
    // Different types should generally differ, but we only assert the equal case.

    std::cout << "PASS" << std::endl;
}

int main() {
    std::cout << "=== GodotPP Variant Tests ===" << std::endl;
    std::cout << std::endl;

    test_construction_and_type_checks();
    test_getters();
    test_comparison_and_string();
    test_copy_and_assignment();
    test_object_refcount();
    test_hash();

    std::cout << std::endl;
    std::cout << "All tests passed!" << std::endl;
    return 0;
}
