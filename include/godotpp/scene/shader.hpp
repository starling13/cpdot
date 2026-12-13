#ifndef GODOTPP_SHADER_HPP
#define GODOTPP_SHADER_HPP

#include "godotpp/scene/resource.hpp"
#include "godotpp/containers/string.hpp"

namespace godot {

// Shader - a shader resource (Godot 3.6: scene/resources/shader.h). Minimal
// faithful subset: holds the shader source code and its type. Held by
// Ref<Shader> in Control's shader overrides.
class Shader : public Resource {
public:
    Shader() = default;
    virtual ~Shader() = default;

    String get_class_name() const override { return "Shader"; }

    // Shader source code (Godot's get_code / set_code).
    void set_code(const String& p_code) { code = p_code; }
    String get_code() const { return code; }

    // Shader type (Godot's get_shader_type), e.g. "canvas" or "shader".
    void set_shader_type(const String& p_type) { shader_type = p_type; }
    String get_shader_type() const { return shader_type; }

protected:
    String code;
    String shader_type;
};

} // namespace godot

#endif // GODOTPP_SHADER_HPP
