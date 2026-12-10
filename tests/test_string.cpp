// String tests (Godot 3.6 String, a std::string wrapper with Godot's API).
//
// Covers construction, comparison, substring/search, case conversion,
// trimming/splitting, numeric formatting/parsing, and hashing.

#include <iostream>
#include <string>

#include "godotpp/containers/string.hpp"

using namespace godot;

#define CHECK(cond, msg) \
    do { if (!(cond)) { std::cerr << "FAIL: " << msg << std::endl; exit(1); } } while (0)

void test_construction() {
    std::cout << "Test: String construction" << std::endl;

    String empty;
    CHECK(empty.is_empty(), "default string is empty");
    CHECK(empty.length() == 0, "default string length is 0");

    String from_cstr("hello");
    CHECK(from_cstr == "hello", "from const char*");
    CHECK(from_cstr.length() == 5, "length of hello");

    String from_std(std::string("world"));
    CHECK(from_std == "world", "from std::string");

    String from_char('a');
    CHECK(from_char == "a", "from char");

    String from_null;
    String null_cstr = String(static_cast<const char*>(nullptr));
    CHECK(null_cstr.is_empty(), "null C-string becomes empty");

    std::cout << "PASS" << std::endl;
}

void test_access_and_modification() {
    std::cout << "Test: String access and modification" << std::endl;

    String s("hello");
    CHECK(s[0] == 'h' && s[4] == 'o', "operator[] access");
    CHECK(s.at(2) == 'l', "at() access");

    s.append(" world");
    CHECK(s == "hello world", "append(const char*)");
    s.append('!');
    CHECK(s == "hello world!", "append(char)");
    s.append(String(" again"));
    CHECK(s == "hello world! again", "append(String)");

    s.insert(6, "X");
    CHECK(s == "hello Xworld! again", "insert at position");

    s.erase(6, 1); // remove the X
    CHECK(s == "hello world! again", "erase one char");

    s.replace(0, 5, "bye");
    CHECK(s == "bye world! again", "replace");

    std::cout << "PASS" << std::endl;
}

void test_operators() {
    std::cout << "Test: String operators" << std::endl;

    String a("ab"), b("cd");
    CHECK((a + b) == "abcd", "String + String");
    CHECK((a + "cd") == "abcd", "String + const char*");
    CHECK((a + 'c') == "abc", "String + char");
    CHECK(("ab" + a) == "abab", "const char* + String");
    CHECK(('a' + a) == "aab", "char + String");

    String c = "ab";
    c += "cd";
    CHECK(c == "abcd", "operator+=");

    CHECK(a == "ab", "operator==");
    CHECK(a != "ac", "operator!=");
    CHECK(a < "ac", "operator<");
    CHECK(a <= "ab", "operator<=");
    CHECK(a > "aa", "operator>");
    CHECK(a >= "ab", "operator>=");
    CHECK(a == "ab", "compare with C-string");

    std::cout << "PASS" << std::endl;
}

void test_substring_and_search() {
    std::cout << "Test: String substring and search" << std::endl;

    String s("hello world");
    CHECK(s.substr(0) == "hello world", "substr from 0");
    CHECK(s.substr(6) == "world", "substr from 6");
    CHECK(s.substr(6, 2) == "wo", "substr with length");

    CHECK(s.find('o') == 4, "find char");
    CHECK(s.find("world") == 6, "find String");
    CHECK(s.find("world", 7) == std::string::npos, "find not present");
    CHECK(s.rfind('o') == 7, "rfind char");
    CHECK(s.rfind("world") == 6, "rfind String");

    CHECK(s.contains("world"), "contains String");
    CHECK(s.contains('w'), "contains char");
    CHECK(!s.contains("xyz"), "contains false");

    CHECK(s.begins_with("hello"), "begins_with");
    CHECK(!s.begins_with("world"), "begins_with false");
    CHECK(s.ends_with("world"), "ends_with");
    CHECK(!s.ends_with("hello"), "ends_with false");

    std::cout << "PASS" << std::endl;
}

void test_case_conversion() {
    std::cout << "Test: String case conversion" << std::endl;

    String s("Hello World");
    CHECK(s.to_lower() == "hello world", "to_lower");
    CHECK(s.to_upper() == "HELLO WORLD", "to_upper");
    // capitalized() uppercases the first character only (the rest is unchanged).
    CHECK(s.capitalized() == "Hello World", "capitalized keeps the rest");
    CHECK(String("hello world").capitalized() == "Hello world", "capitalized first char");

    String mixed("aBcDeF");
    CHECK(mixed.to_lower() == "abcdef", "to_lower mixed");
    CHECK(mixed.to_upper() == "ABCDEF", "to_upper mixed");

    std::cout << "PASS" << std::endl;
}

void test_trimming() {
    std::cout << "Test: String trimming" << std::endl;

    String s("  hello world  ");
    CHECK(s.trimmed() == "hello world", "trimmed");
    CHECK(s.strip_edges() == "hello world", "strip_edges");

    String p("prefix-suffix");
    CHECK(p.trim_prefix("prefix-") == "suffix", "trim_prefix");
    CHECK(p.trim_suffix("-suffix") == "prefix", "trim_suffix");
    CHECK(p.trim_prefix("other") == "prefix-suffix", "trim_prefix no-op");
    CHECK(p.trim_suffix("other") == "prefix-suffix", "trim_suffix no-op");

    std::cout << "PASS" << std::endl;
}

void test_numbering() {
    std::cout << "Test: String numeric formatting and parsing" << std::endl;

    CHECK(String::num(1.5, 2) == "1.50", "num with decimals");
    CHECK(String::num(100) == "100.000000", "num default (std::to_string)");
    CHECK(String::num_int64(42) == "42", "num_int64");

    CHECK(String("42").to_int() == 42, "to_int");
    CHECK(String("-7").to_int() == -7, "to_int negative");
    CHECK(std::abs(String("3.14").to_float() - 3.14f) < 1e-6f, "to_float");
    CHECK(std::abs(String("2.71").to_double() - 2.71) < 1e-6, "to_double");

    std::cout << "PASS" << std::endl;
}

void test_hash() {
    std::cout << "Test: String hash" << std::endl;

    CHECK(String("abc").hash() == String("abc").hash(), "equal strings hash equally");
    CHECK(String::empty().hash() == String().hash(), "empty string hash consistent");
    // Hash is implementation-defined, so we only check consistency, not values.

    std::cout << "PASS" << std::endl;
}

int main() {
    std::cout << "=== GodotPP String Tests ===" << std::endl;
    std::cout << std::endl;

    test_construction();
    test_access_and_modification();
    test_operators();
    test_substring_and_search();
    test_case_conversion();
    test_trimming();
    test_numbering();
    test_hash();

    std::cout << std::endl;
    std::cout << "All tests passed!" << std::endl;
    return 0;
}
