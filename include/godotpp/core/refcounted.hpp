#ifndef GODOTPP_REFCOUNTED_HPP
#define GODOTPP_REFCOUNTED_HPP

#include "godotpp/containers/string.hpp"
#include <atomic>
#include <memory>

namespace godot {

// Reference-counted base class
class RefCounted {
protected:
    ::std::atomic<int> refcount{0};
    bool weak_ref_counted{false};

public:
    RefCounted() = default;
    virtual ~RefCounted() = default;

    // Get class name (for type identification)
    virtual String get_class_name() const { return "RefCounted"; }

    // Prevent copying
    RefCounted(const RefCounted&) = delete;
    RefCounted& operator=(const RefCounted&) = delete;

    // Allow moving
    RefCounted(RefCounted&&) = default;
    RefCounted& operator=(RefCounted&&) = default;

    // Reference counting
    void ref() {
        refcount.fetch_add(1, ::std::memory_order_relaxed);
    }

    void unref() {
        int count = refcount.fetch_sub(1, ::std::memory_order_acq_rel);
        if (count == 1) {
            delete this;
        }
    }

    int get_reference_count() const {
        return refcount.load(::std::memory_order_relaxed);
    }

    void set_weak_ref_counted(bool p_enable) {
        weak_ref_counted = p_enable;
    }

    bool is_weak_ref_counted() const {
        return weak_ref_counted;
    }
};

// Smart pointer for reference-counted objects (Godot's Ref<T>)
template <typename T>
class Ref {
public:
    Ref() : _ptr(nullptr) {}

    explicit Ref(T* p_ptr) : _ptr(p_ptr) {
        if (_ptr) _ptr->ref();
    }

    // Copy constructor
    Ref(const Ref& other) : _ptr(other._ptr) {
        if (_ptr) _ptr->ref();
    }

    // Move constructor
    Ref(Ref&& other) noexcept : _ptr(other._ptr) {
        other._ptr = nullptr;
    }

    // Copy assignment
    Ref& operator=(const Ref& other) {
        if (&other != this) {
            T* old_ptr = _ptr;
            _ptr = other._ptr;
            if (_ptr) _ptr->ref();
            if (old_ptr) old_ptr->unref();
        }
        return *this;
    }

    // Move assignment
    Ref& operator=(Ref&& other) noexcept {
        if (&other != this) {
            T* old_ptr = _ptr;
            _ptr = other._ptr;
            other._ptr = nullptr;
            if (old_ptr) old_ptr->unref();
        }
        return *this;
    }

    // Assignment from raw pointer
    Ref& operator=(T* p_ptr) {
        T* old_ptr = _ptr;
        _ptr = p_ptr;
        if (_ptr) _ptr->ref();
        if (old_ptr) old_ptr->unref();
        return *this;
    }

    // Destructor
    ~Ref() {
        if (_ptr) _ptr->unref();
    }

    // Accessors
    T& operator*() const { return *_ptr; }
    T* operator->() const { return _ptr; }
    T* get_ptr() const { return _ptr; }

    // Comparison
    bool operator==(const Ref& other) const { return _ptr == other._ptr; }
    bool operator!=(const Ref& other) const { return _ptr != other._ptr; }
    bool operator==(T* p_ptr) const { return _ptr == p_ptr; }
    bool operator!=(T* p_ptr) const { return _ptr != p_ptr; }
    explicit operator bool() const { return _ptr != nullptr; }

    // Reset
    void clear() {
        if (_ptr) _ptr->unref();
        _ptr = nullptr;
    }

    // Get internal reference count (for debugging)
    int get_reference_count() const {
        return _ptr ? _ptr->get_reference_count() : 0;
    }

private:
    T* _ptr;
};

} // namespace godot

#endif // GODOTPP_REFCOUNTED_HPP
