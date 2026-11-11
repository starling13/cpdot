#ifndef GODOTPP_REFCOUNTED_HPP
#define GODOTPP_REFCOUNTED_HPP

#include "godotpp/core/object.hpp"
#include <type_traits>

namespace godot {

// RefCounted - objects whose lifetime is managed by reference counting
// (Godot: core/ref_counted.h). Inherits the refcount machinery from Object;
// enabling it here is what makes unref() delete the instance at zero.
class RefCounted : public Object {
public:
    RefCounted() {
        reference_counting_enabled = true;
    }

    ~RefCounted() override = default;

    String get_class_name() const override { return "RefCounted"; }

    // Weak ref tracking (Godot's weakref support, simplified)
    void set_weak_ref_counted(bool p_enable) {
        weak_ref_counted = p_enable;
    }

    bool is_weak_ref_counted() const { return weak_ref_counted; }

protected:
    RefCounted(const RefCounted&) = delete;
    RefCounted& operator=(const RefCounted&) = delete;

    // Allow moving
    RefCounted(RefCounted&&) = default;
    RefCounted& operator=(RefCounted&&) = default;

private:
    bool weak_ref_counted{false};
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

    // Converting constructor (Godot's Ref<T> accepts derived types, e.g. Ref<BoxMesh> -> Ref<Mesh>)
    template <typename U, typename = typename ::std::enable_if<
                  ::std::is_convertible<U*, T*>::value>::type>
    Ref(const Ref<U>& other) : _ptr(other.get_ptr()) {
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

    // Converting assignment (Ref<BoxMesh> -> Ref<Mesh>, etc.)
    template <typename U, typename = typename ::std::enable_if<
                  ::std::is_convertible<U*, T*>::value>::type>
    Ref& operator=(const Ref<U>& other) {
        T* old_ptr = _ptr;
        _ptr = other.get_ptr();
        if (_ptr) _ptr->ref();
        if (old_ptr) old_ptr->unref();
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

    bool is_null() const { return _ptr == nullptr; }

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
