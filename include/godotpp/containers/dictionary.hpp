#ifndef GODOTPP_DICTIONARY_HPP
#define GODOTPP_DICTIONARY_HPP

#include <unordered_map>
#include <iterator>
#include <stdexcept>
#include "godotpp/containers/variant.hpp"
#include "godotpp/containers/list.hpp"

namespace godot {

// Godot-style Dictionary container (key-value pairs)
template <typename K, typename V, typename Hash = std::hash<K>, typename KeyEqual = std::equal_to<K>>
class Dictionary {
public:
    using key_type = K;
    using mapped_type = V;
    using value_type = std::pair<const K, V>;
    using size_type = size_t;
    using difference_type = ptrdiff_t;
    using hasher = Hash;
    using key_equal = KeyEqual;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;
    using iterator = typename std::unordered_map<K, V, Hash, KeyEqual>::iterator;
    using const_iterator = typename std::unordered_map<K, V, Hash, KeyEqual>::const_iterator;

    // Constructors
    Dictionary() = default;
    explicit Dictionary(size_type p_bucket_count, const Hash& p_hash = Hash(), const KeyEqual& p_eq = KeyEqual())
        : data(p_bucket_count, p_hash, p_eq) {}
    Dictionary(std::initializer_list<value_type> p_init) : data(p_init) {}
    Dictionary(std::initializer_list<value_type> p_init, size_type p_bucket_count,
               const Hash& p_hash = Hash(), const KeyEqual& p_eq = KeyEqual())
        : data(p_init, p_bucket_count, p_hash, p_eq) {}

    // Copy and move
    Dictionary(const Dictionary& other) = default;
    Dictionary(Dictionary&& other) noexcept = default;
    Dictionary& operator=(const Dictionary& other) = default;
    Dictionary& operator=(Dictionary&& other) noexcept = default;

    // Iterators
    iterator begin() { return data.begin(); }
    iterator end() { return data.end(); }
    const_iterator begin() const { return data.begin(); }
    const_iterator end() const { return data.end(); }
    const_iterator cbegin() const { return data.cbegin(); }
    const_iterator cend() const { return data.cend(); }

    // Capacity
    bool is_empty() const { return data.empty(); }
    size_type size() const { return data.size(); }
    void clear() { data.clear(); }

    // Insert
    std::pair<iterator, bool> insert(const value_type& p_value) { return data.insert(p_value); }
    std::pair<iterator, bool> insert(value_type&& p_value) { return data.insert(std::move(p_value)); }
    iterator insert(iterator p_hint, const value_type& p_value) { return data.insert(p_hint, p_value); }
    iterator insert(iterator p_hint, value_type&& p_value) { return data.insert(p_hint, std::move(p_value)); }
    template <typename InputIt>
    void insert(InputIt p_first, InputIt p_last) { data.insert(p_first, p_last); }
    void insert(std::initializer_list<value_type> p_init) { data.insert(p_init); }

    // Insert or assign (Godot-style)
    void set(const K& p_key, const V& p_value) {
        data[p_key] = p_value;
    }

    void set(const K& p_key, V&& p_value) {
        data[p_key] = std::move(p_value);
    }

    // Erase
    size_type erase(const K& p_key) { return data.erase(p_key); }
    iterator erase(iterator p_pos) { return data.erase(p_pos); }
    size_type erase(iterator p_first, iterator p_last) { return data.erase(p_first, p_last); }

    // Search
    bool has(const K& p_key) const { return data.find(p_key) != data.end(); }
    size_type count(const K& p_key) const { return data.count(p_key); }
    iterator find(const K& p_key) { return data.find(p_key); }
    const_iterator find(const K& p_key) const { return data.find(p_key); }

    std::pair<iterator, iterator> equal_range(const K& p_key) { return data.equal_range(p_key); }
    std::pair<const_iterator, const_iterator> equal_range(const K& p_key) const { return data.equal_range(p_key); }

    // Access
    V& operator[](const K& p_key) { return data[p_key]; }
    V& operator[](K&& p_key) { return data[std::move(p_key)]; }
    V& at(const K& p_key) { return data.at(p_key); }
    const V& at(const K& p_key) const { return data.at(p_key); }

    // Get with default (Godot-style)
    V get(const K& p_key, const V& p_default = V()) const {
        auto it = data.find(p_key);
        if (it != data.end()) {
            return it->second;
        }
        return p_default;
    }

    // Get with key removal (Godot-style)
    V get_and_erase(const K& p_key, const V& p_default = V()) {
        auto it = data.find(p_key);
        if (it != data.end()) {
            V value = std::move(it->second);
            data.erase(it);
            return value;
        }
        return p_default;
    }

    // Remove and return value (Godot-style)
    bool erase_with_value(const K& p_key, V& p_value_out) {
        auto it = data.find(p_key);
        if (it != data.end()) {
            p_value_out = std::move(it->second);
            data.erase(it);
            return true;
        }
        return false;
    }

    // Keys and values. (List wraps std::list, which has no reserve(), so the
    // result is built by push_back without pre-allocation.)
    template <typename Container = List<K>>
    Container keys() const {
        Container result;
        for (const auto& pair : data) {
            result.push_back(pair.first);
        }
        return result;
    }

    template <typename Container = List<V>>
    Container values() const {
        Container result;
        for (const auto& pair : data) {
            result.push_back(pair.second);
        }
        return result;
    }

    // Merge (Godot-style)
    void merge(const Dictionary& p_other) {
        for (const auto& pair : p_other.data) {
            data[pair.first] = pair.second;
        }
    }

    void merge(const Dictionary& p_other, bool p_overwrite) {
        for (const auto& pair : p_other.data) {
            if (p_overwrite || !has(pair.first)) {
                data[pair.first] = pair.second;
            }
        }
    }

    // Utility
    void swap(Dictionary& p_other) { data.swap(p_other.data); }
    void reserve(size_type p_count) { data.reserve(p_count); }
    size_type bucket_count() const { return data.bucket_count(); }
    float load_factor() const { return data.load_factor(); }
    void rehash(size_type p_count) { data.rehash(p_count); }

    const Hash& hash_function() const { return data.hash_function(); }
    const KeyEqual& key_eq() const { return data.key_eq(); }

    // Underlying container access
    const std::unordered_map<K, V, Hash, KeyEqual>& _data() const { return data; }

private:
    std::unordered_map<K, V, Hash, KeyEqual> data;
};

// Free functions
template <typename K, typename V, typename Hash, typename KeyEqual>
void swap(Dictionary<K, V, Hash, KeyEqual>& a, Dictionary<K, V, Hash, KeyEqual>& b) {
    a.swap(b);
}

// Common type aliases
using StringDictionary = Dictionary<String, Variant>;

} // namespace godot

#endif // GODOTPP_DICTIONARY_HPP
