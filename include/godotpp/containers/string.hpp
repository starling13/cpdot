#ifndef GODOTPP_STRING_HPP
#define GODOTPP_STRING_HPP

#include <string>
#include <algorithm>
#include <cctype>

namespace godot {

// Godot-style String class wrapping std::string
class String {
public:
    using iterator = std::string::iterator;
    using const_iterator = std::string::const_iterator;

    // Constructors
    String() = default;
    String(const String& other) = default;
    String(String&& other) noexcept = default;
    explicit String(const std::string& p_str) : str(p_str) {}
    String(const char* p_str) : str(p_str ? p_str : "") {}
    String(char p_char) : str(1, p_char) {}

    // Assignment
    String& operator=(const String& other) = default;
    String& operator=(String&& other) noexcept = default;
    String& operator=(const std::string& p_str) { str = p_str; return *this; }
    String& operator=(const char* p_str) { str = p_str ? p_str : ""; return *this; }
    String& operator=(char p_char) { str = std::string(1, p_char); return *this; }

    // Conversion to std::string
    operator std::string() const { return str; }
    const char* utf8() const { return str.c_str(); }

    // Capacity
    size_t length() const { return str.length(); }
    size_t size() const { return str.size(); }
    bool is_empty() const { return str.empty(); }
    void reserve(size_t p_size) { str.reserve(p_size); }

    // Access
    char operator[](size_t p_idx) const { return str[p_idx]; }
    char& operator[](size_t p_idx) { return str[p_idx]; }
    char at(size_t p_idx) const { return str.at(p_idx); }
    char& at(size_t p_idx) { return str.at(p_idx); }

    // Iterators
    iterator begin() { return str.begin(); }
    iterator end() { return str.end(); }
    const_iterator begin() const { return str.begin(); }
    const_iterator end() const { return str.end(); }
    const_iterator cbegin() const { return str.cbegin(); }
    const_iterator cend() const { return str.cend(); }

    // Modification
    void clear() { str.clear(); }
    void append(const String& p_str) { str.append(p_str.str); }
    void append(const char* p_str) { str.append(p_str); }
    void append(char p_char) { str.push_back(p_char); }
    void insert(size_t p_pos, const String& p_str) { str.insert(p_pos, p_str.str); }
    void insert(size_t p_pos, char p_char) { str.insert(p_pos, 1, p_char); }
    void erase(size_t p_pos, size_t p_len = std::string::npos) { str.erase(p_pos, p_len); }
    void replace(size_t p_pos, size_t p_len, const String& p_str) { str.replace(p_pos, p_len, p_str.str); }

    // Operators
    String operator+(const String& p_str) const { return String(str + p_str.str); }
    String operator+(const char* p_str) const { return String(str + p_str); }
    String operator+(char p_char) const { return String(str + std::string(1, p_char)); }
    String& operator+=(const String& p_str) { str += p_str.str; return *this; }
    String& operator+=(const char* p_str) { str += p_str; return *this; }
    String& operator+=(char p_char) { str += p_char; return *this; }

    bool operator==(const String& p_str) const { return str == p_str.str; }
    bool operator!=(const String& p_str) const { return str != p_str.str; }
    bool operator<(const String& p_str) const { return str < p_str.str; }
    bool operator<=(const String& p_str) const { return str <= p_str.str; }
    bool operator>(const String& p_str) const { return str > p_str.str; }
    bool operator>=(const String& p_str) const { return str >= p_str.str; }

    // Comparison with C-string
    bool operator==(const char* p_str) const { return str == p_str; }
    bool operator!=(const char* p_str) const { return str != p_str; }

    // Substrings
    String substr(size_t p_pos, size_t p_len = std::string::npos) const {
        return String(str.substr(p_pos, p_len));
    }

    // Search
    size_t find(char p_char, size_t p_pos = 0) const { return str.find(p_char, p_pos); }
    size_t find(const String& p_str, size_t p_pos = 0) const { return str.find(p_str.str, p_pos); }
    size_t find(const char* p_str, size_t p_pos = 0) const { return str.find(p_str, p_pos); }
    size_t rfind(char p_char, size_t p_pos = std::string::npos) const { return str.rfind(p_char, p_pos); }
    size_t rfind(const String& p_str, size_t p_pos = std::string::npos) const { return str.rfind(p_str.str, p_pos); }

    bool contains(const String& p_str) const { return str.find(p_str.str) != std::string::npos; }
    bool contains(char p_char) const { return str.find(p_char) != std::string::npos; }
    bool begins_with(const String& p_str) const {
        return str.size() >= p_str.str.size() && str.compare(0, p_str.str.size(), p_str.str) == 0;
    }
    bool ends_with(const String& p_str) const {
        if (p_str.str.size() > str.size()) return false;
        return str.compare(str.size() - p_str.str.size(), p_str.str.size(), p_str.str) == 0;
    }

    // Case conversion
    String to_lower() const {
        String result = *this;
        std::transform(result.str.begin(), result.str.end(), result.str.begin(),
                       [](unsigned char c) { return std::tolower(c); });
        return result;
    }

    String to_upper() const {
        String result = *this;
        std::transform(result.str.begin(), result.str.end(), result.str.begin(),
                       [](unsigned char c) { return std::toupper(c); });
        return result;
    }

    String capitalized() const {
        if (str.empty()) return *this;
        String result = *this;
        result.str[0] = std::toupper(static_cast<unsigned char>(str[0]));
        return result;
    }

    // Trimming
    String trim_prefix(const String& p_prefix) const {
        if (begins_with(p_prefix)) {
            return substr(p_prefix.length());
        }
        return *this;
    }

    String trim_suffix(const String& p_suffix) const {
        if (ends_with(p_suffix)) {
            return substr(0, length() - p_suffix.length());
        }
        return *this;
    }

    String trimmed() const {
        size_t start = 0;
        size_t end = str.length();
        while (start < end && std::isspace(static_cast<unsigned char>(str[start]))) start++;
        while (end > start && std::isspace(static_cast<unsigned char>(str[end - 1]))) end--;
        return substr(start, end - start);
    }

    // Splitting
    String strip_edges() const { return trimmed(); }

    // Formatting
    static String num(double p_val, int p_decimals = -1) {
        if (p_decimals < 0) {
            return String(std::to_string(p_val));
        }
        char buf[64];
        snprintf(buf, sizeof(buf), "%.*f", p_decimals, p_val);
        return String(buf);
    }

    static String num_int64(int64_t p_val) {
        return String(std::to_string(p_val));
    }

    // Parsing
    int to_int() const { return std::stoi(str); }
    float to_float() const { return std::stof(str); }
    double to_double() const { return std::stod(str); }

    // Hash
    size_t hash() const {
        return std::hash<std::string>{}(str);
    }

    // Static empty string
    static const String& empty() {
        static String empty_str;
        return empty_str;
    }

private:
    std::string str;
};

// Stream operators
inline String operator+(const char* p_str, const String& s) {
    return String(p_str) + s;
}

inline String operator+(char p_char, const String& s) {
    return String(p_char) + s;
}

} // namespace godot

// Hash support for std::unordered_map
namespace std {
template <>
struct hash<godot::String> {
    size_t operator()(const godot::String& s) const {
        return s.hash();
    }
};
}

#endif // GODOTPP_STRING_HPP
