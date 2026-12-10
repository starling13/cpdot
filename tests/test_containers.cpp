// Container tests (Godot-style List, Set, Dictionary).
//
// Covers the core operations of each container: List (push/pop/insert/erase/
// sort/reverse/unique/remove), Set (insert/has/find/erase/bounds/uniqueness),
// and Dictionary (set/get/operator[]/at/erase/merge/keys/values).

#include <iostream>
#include <functional>

#include "godotpp/containers/list.hpp"
#include "godotpp/containers/set.hpp"
#include "godotpp/containers/dictionary.hpp"
#include "godotpp/containers/string.hpp"
#include "godotpp/containers/variant.hpp"

using namespace godot;

#define CHECK(cond, msg) \
    do { if (!(cond)) { std::cerr << "FAIL: " << msg << std::endl; exit(1); } } while (0)

// ---------------------------------------------------------------------------
// List
// ---------------------------------------------------------------------------

void test_list() {
    std::cout << "Test: List" << std::endl;

    List<int> l;
    CHECK(l.is_empty() && l.size() == 0, "empty list");

    l.push_back(1);
    l.push_back(2);
    l.push_back(3);
    CHECK(l.size() == 3, "push_back size");
    CHECK(l.front() == 1 && l.back() == 3, "front/back");

    l.push_front(0);
    CHECK(l.front() == 0 && l.size() == 4, "push_front");

    l.pop_front();
    CHECK(l.front() == 1, "pop_front");
    l.pop_back();
    CHECK(l.back() == 2, "pop_back");

    // Insert at a position (List has no operator[]; use an iterator).
    l.insert(std::next(l.begin(), 1), 9); // 1, 9, 2
    CHECK(l.size() == 3, "insert at position size");
    auto it = std::next(l.begin(), 1);
    CHECK(*it == 9, "insert via iterator");

    // has / count.
    CHECK(l.has(1) && l.has(2) && l.has(9), "has");
    CHECK(!l.has(5), "has false");
    CHECK(l.count(1) == 1, "count");

    // Erase by value.
    l.remove(9);
    CHECK(l.size() == 2 && !l.has(9), "remove by value");

    // sort / reverse.
    List<int> s;
    s.push_back(3);
    s.push_back(1);
    s.push_back(2);
    s.sort();
    CHECK(s.front() == 1 && s.back() == 3, "sort");
    s.reverse();
    CHECK(s.front() == 3 && s.back() == 1, "reverse");

    // unique.
    List<int> u;
    u.push_back(1);
    u.push_back(1);
    u.push_back(2);
    u.push_back(2);
    u.push_back(2);
    u.unique();
    CHECK(u.size() == 2 && u.front() == 1 && u.back() == 2, "unique");

    // remove_if.
    List<int> rf;
    rf.push_back(1);
    rf.push_back(2);
    rf.push_back(3);
    rf.remove_if([](int v) { return v % 2 == 0; });
    CHECK(rf.size() == 2 && rf.front() == 1 && rf.back() == 3, "remove_if");

    // initializer_list constructor and resize.
    List<int> il{1, 2, 3};
    CHECK(il.size() == 3 && il.front() == 1, "initializer_list");
    List<int> rs(4, 7);
    CHECK(rs.size() == 4 && rs.back() == 7, "resize with value");

    // clear.
    il.clear();
    CHECK(il.is_empty(), "clear");

    std::cout << "PASS" << std::endl;
}

// ---------------------------------------------------------------------------
// Set
// ---------------------------------------------------------------------------

void test_set() {
    std::cout << "Test: Set" << std::endl;

    Set<int> s;
    CHECK(s.is_empty() && s.size() == 0, "empty set");

    auto r1 = s.insert(3);
    CHECK(r1.second, "insert new returns true");
    auto r2 = s.insert(3);
    CHECK(!r2.second, "insert duplicate returns false");
    CHECK(s.size() == 1, "set keeps unique elements");

    s.insert(1);
    s.insert(2);
    s.insert(4);
    CHECK(s.size() == 4, "size after inserts");
    CHECK(s.has(1) && s.has(4) && !s.has(5), "has");
    CHECK(s.count(1) == 1, "count");
    CHECK(s.find(1) != s.end(), "find present");
    CHECK(s.find(5) == s.end(), "find absent");

    // Sorted order.
    int first = *s.begin();
    CHECK(first == 1, "set is sorted (first = 1)");

    // Bounds.
    CHECK(s.lower_bound(2) != s.end() && *s.lower_bound(2) == 2, "lower_bound");
    CHECK(s.upper_bound(2) != s.end() && *s.upper_bound(2) == 3, "upper_bound");

    // Erase.
    CHECK(s.erase(2) == 1, "erase present returns 1");
    CHECK(!s.has(2), "erased element gone");
    CHECK(s.erase(99) == 0, "erase absent returns 0");
    CHECK(s.size() == 3, "size after erase");

    // clear.
    s.clear();
    CHECK(s.is_empty(), "clear");

    std::cout << "PASS" << std::endl;
}

// ---------------------------------------------------------------------------
// Dictionary
// ---------------------------------------------------------------------------

void test_dictionary() {
    std::cout << "Test: Dictionary" << std::endl;

    Dictionary<String, int> d;
    CHECK(d.is_empty() && d.size() == 0, "empty dictionary");

    d.set("a", 1);
    d.set("b", 2);
    d.set("c", 3);
    CHECK(d.size() == 3, "size after set");
    CHECK(d.has("a") && !d.has("z"), "has");
    CHECK(d.count("a") == 1, "count");

    // operator[] and at.
    CHECK(d["a"] == 1, "operator[] get");
    d["d"] = 4;
    CHECK(d["d"] == 4 && d.size() == 4, "operator[] insert");
    CHECK(d.at("b") == 2, "at");

    // get with default.
    CHECK(d.get("a") == 1, "get present");
    CHECK(d.get("missing", 0) == 0, "get absent with default");

    // set overwrites.
    d.set("a", 10);
    CHECK(d["a"] == 10, "set overwrites");

    // erase.
    CHECK(d.erase("a") == 1, "erase present");
    CHECK(!d.has("a"), "erased gone");
    CHECK(d.erase("zzz") == 0, "erase absent");

    // erase_with_value / get_and_erase.
    int out;
    CHECK(d.erase_with_value("b", out), "erase_with_value present");
    CHECK(out == 2, "erase_with_value returns value");
    CHECK(!d.has("b"), "erase_with_value removed");
    CHECK(!d.erase_with_value("b", out), "erase_with_value absent");

    CHECK(d.get_and_erase("c") == 3, "get_and_erase present");
    CHECK(d.get_and_erase("c", 0) == 0, "get_and_erase absent with default");
    CHECK(!d.has("c"), "get_and_erase removed");

    // keys / values.
    List<String> keys = d.keys();
    CHECK(keys.size() == 1 && keys.front() == "d", "keys");
    List<int> values = d.values();
    CHECK(values.size() == 1 && values.front() == 4, "values");

    // merge.
    Dictionary<String, int> other;
    other.set("a", 100);
    other.set("e", 5);
    d.merge(other); // overwrite existing
    CHECK(d["a"] == 100 && d["e"] == 5, "merge overwrite");

    Dictionary<String, int> other2;
    other2.set("a", 200);
    other2.set("f", 6);
    d.merge(other2, false); // do not overwrite
    CHECK(d["a"] == 100, "merge no-overwrite keeps existing");
    CHECK(d["f"] == 6, "merge no-overwrite adds new");

    // clear.
    d.clear();
    CHECK(d.is_empty(), "clear");

    std::cout << "PASS" << std::endl;
}

void test_string_dictionary() {
    std::cout << "Test: StringDictionary (Dictionary<String, Variant>)" << std::endl;

    StringDictionary d;
    d.set("name", Variant("Alice"));
    d.set("age", Variant(30));
    CHECK(d.has("name"), "has");
    CHECK(d["name"].as_string() == "Alice", "string value");
    CHECK(d["age"].as_int() == 30, "int value");
    CHECK(d.get("missing", Variant(0)).as_int() == 0, "get default");

    std::cout << "PASS" << std::endl;
}

int main() {
    std::cout << "=== GodotPP Container Tests ===" << std::endl;
    std::cout << std::endl;

    test_list();
    test_set();
    test_dictionary();
    test_string_dictionary();

    std::cout << std::endl;
    std::cout << "All tests passed!" << std::endl;
    return 0;
}
