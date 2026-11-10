#ifndef GODOTPP_LIST_HPP
#define GODOTPP_LIST_HPP

#include <list>
#include <iterator>
#include <algorithm>

namespace godot {

// Godot-style List container (doubly-linked list)
template <typename T>
class List {
public:
    using value_type = T;
    using size_type = size_t;
    using difference_type = ptrdiff_t;
    using reference = T&;
    using const_reference = const T&;
    using pointer = T*;
    using const_pointer = const T*;
    using iterator = typename std::list<T>::iterator;
    using const_iterator = typename std::list<T>::const_iterator;

    // Constructors
    List() = default;
    explicit List(size_type p_count, const T& p_value = T()) : data(p_count, p_value) {}
    List(std::initializer_list<T> p_init) : data(p_init) {}

    // Copy and move
    List(const List& other) = default;
    List(List&& other) noexcept = default;
    List& operator=(const List& other) = default;
    List& operator=(List&& other) noexcept = default;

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
    void resize(size_type p_count, const T& p_value = T()) { data.resize(p_count, p_value); }

    // Access
    reference front() { return data.front(); }
    const_reference front() const { return data.front(); }
    reference back() { return data.back(); }
    const_reference back() const { return data.back(); }

    // Modification
    void push_back(const T& p_value) { data.push_back(p_value); }
    void push_back(T&& p_value) { data.push_back(std::move(p_value)); }
    void push_front(const T& p_value) { data.push_front(p_value); }
    void push_front(T&& p_value) { data.push_front(std::move(p_value)); }
    void pop_back() { data.pop_back(); }
    void pop_front() { data.pop_front(); }

    iterator insert(iterator p_pos, const T& p_value) { return data.insert(p_pos, p_value); }
    iterator insert(iterator p_pos, T&& p_value) { return data.insert(p_pos, std::move(p_value)); }
    iterator insert(iterator p_pos, size_type p_count, const T& p_value) {
        return data.insert(p_pos, p_count, p_value);
    }

    iterator erase(iterator p_pos) { return data.erase(p_pos); }
    iterator erase(iterator p_first, iterator p_last) { return data.erase(p_first, p_last); }

    void remove(const T& p_value) { data.remove(p_value); }
    template <typename Predicate>
    void remove_if(Predicate p_pred) { data.remove_if(p_pred); }

    void unique() { data.unique(); }
    template <typename BinaryPredicate>
    void unique(BinaryPredicate p_pred) { data.unique(p_pred); }

    void splice(iterator p_pos, List& p_other) { data.splice(p_pos, p_other.data); }
    void splice(iterator p_pos, List& p_other, iterator p_it) {
        data.splice(p_pos, p_other.data, p_it);
    }
    void splice(iterator p_pos, List& p_other, iterator p_first, iterator p_last) {
        data.splice(p_pos, p_other.data, p_first, p_last);
    }

    void remove_and_swap(const T& p_value) {
        auto it = std::find(begin(), end(), p_value);
        if (it != end()) {
            if (std::next(it) != end()) {
                *it = std::move(*std::next(it));
                data.erase(std::next(it));
            } else {
                data.pop_back();
            }
        }
    }

    void sort() { data.sort(); }
    template <typename Compare>
    void sort(Compare p_comp) { data.sort(p_comp); }

    void reverse() { data.reverse(); }

    // Search
    bool has(const T& p_value) const {
        return std::find(begin(), end(), p_value) != end();
    }

    size_type count(const T& p_value) const {
        return std::count(begin(), end(), p_value);
    }

    // Utility
    void swap(List& p_other) { data.swap(p_other.data); }

    // Underlying container access (for compatibility)
    const std::list<T>& _data() const { return data; }

private:
    std::list<T> data;
};

// Free functions
template <typename T>
void swap(List<T>& a, List<T>& b) { a.swap(b); }

} // namespace godot

#endif // GODOTPP_LIST_HPP
