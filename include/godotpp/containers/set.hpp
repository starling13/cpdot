#ifndef GODOTPP_SET_HPP
#define GODOTPP_SET_HPP

#include <set>
#include <iterator>

namespace godot {

// Godot-style Set container (sorted unique elements)
template <typename T, typename Compare = std::less<T>>
class Set {
public:
    using value_type = T;
    using size_type = size_t;
    using difference_type = ptrdiff_t;
    using key_type = T;
    using mapped_type = void;
    using reference = T&;
    using const_reference = const T&;
    using pointer = T*;
    using const_pointer = const T*;
    using iterator = typename std::set<T, Compare>::iterator;
    using const_iterator = typename std::set<T, Compare>::const_iterator;
    using key_compare = Compare;
    using value_compare = Compare;

    // Constructors
    Set() = default;
    explicit Set(const Compare& p_comp) : data(p_comp) {}
    Set(std::initializer_list<T> p_init) : data(p_init) {}
    Set(std::initializer_list<T> p_init, const Compare& p_comp) : data(p_init, p_comp) {}

    // Copy and move
    Set(const Set& other) = default;
    Set(Set&& other) noexcept = default;
    Set& operator=(const Set& other) = default;
    Set& operator=(Set&& other) noexcept = default;

    // Iterators
    iterator begin() { return data.begin(); }
    iterator end() { return data.end(); }
    const_iterator begin() const { return data.begin(); }
    const_iterator end() const { return data.end(); }
    const_iterator cbegin() const { return data.cbegin(); }
    const_iterator cend() const { return data.cend(); }
    iterator rbegin() { return data.rbegin(); }
    iterator rend() { return data.rend(); }
    const_iterator rbegin() const { return data.rbegin(); }
    const_iterator rend() const { return data.rend(); }

    // Capacity
    bool is_empty() const { return data.empty(); }
    size_type size() const { return data.size(); }
    void clear() { data.clear(); }

    // Insert
    std::pair<iterator, bool> insert(const T& p_value) { return data.insert(p_value); }
    std::pair<iterator, bool> insert(T&& p_value) { return data.insert(std::move(p_value)); }
    iterator insert(iterator p_hint, const T& p_value) { return data.insert(p_hint, p_value); }
    iterator insert(iterator p_hint, T&& p_value) { return data.insert(p_hint, std::move(p_value)); }
    template <typename InputIt>
    void insert(InputIt p_first, InputIt p_last) { data.insert(p_first, p_last); }
    void insert(std::initializer_list<T> p_init) { data.insert(p_init); }

    // Erase
    size_type erase(const T& p_key) { return data.erase(p_key); }
    iterator erase(iterator p_pos) { return data.erase(p_pos); }
    size_type erase(iterator p_first, iterator p_last) { return data.erase(p_first, p_last); }

    // Search
    bool has(const T& p_key) const { return data.find(p_key) != data.end(); }
    size_type count(const T& p_key) const { return data.count(p_key); }
    iterator find(const T& p_key) { return data.find(p_key); }
    const_iterator find(const T& p_key) const { return data.find(p_key); }

    iterator lower_bound(const T& p_key) { return data.lower_bound(p_key); }
    const_iterator lower_bound(const T& p_key) const { return data.lower_bound(p_key); }
    iterator upper_bound(const T& p_key) { return data.upper_bound(p_key); }
    const_iterator upper_bound(const T& p_key) const { return data.upper_bound(p_key); }

    std::pair<iterator, iterator> equal_range(const T& p_key) { return data.equal_range(p_key); }
    std::pair<const_iterator, const_iterator> equal_range(const T& p_key) const { return data.equal_range(p_key); }

    // Comparison
    bool operator==(const Set& p_other) const { return data == p_other.data; }
    bool operator!=(const Set& p_other) const { return data != p_other.data; }
    bool operator<(const Set& p_other) const { return data < p_other.data; }
    bool operator<=(const Set& p_other) const { return data <= p_other.data; }
    bool operator>(const Set& p_other) const { return data > p_other.data; }
    bool operator>=(const Set& p_other) const { return data >= p_other.data; }

    // Utility
    void swap(Set& p_other) { data.swap(p_other.data); }
    const Compare& key_comp() const { return data.key_comp(); }
    const Compare& value_comp() const { return data.value_comp(); }

    // Underlying container access
    const std::set<T, Compare>& _data() const { return data; }

private:
    std::set<T, Compare> data;
};

// Free functions
template <typename T, typename Compare>
void swap(Set<T, Compare>& a, Set<T, Compare>& b) { a.swap(b); }

} // namespace godot

#endif // GODOTPP_SET_HPP
