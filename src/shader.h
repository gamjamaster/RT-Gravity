#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>
#include <unordered_map>

class Shader {
public:
    Shader() = default;
    Shader(const std::string& vertPath, const std::string& fragPath);
    ~Shader();

    // Disable copy, allow move
    Shader(const Shader&)            = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    void         bind()   const;
    void         unbind() const;
    bool         valid()  const { return m_id != 0; }
    GLuint       id()     const { return m_id; }

    void setInt   (const std::string& name, int v)             const;
    void setFloat (const std::string& name, float v)           const;
    void setBool  (const std::string& name, bool v)            const;
    void setVec2  (const std::string& name, const glm::vec2&)  const;
    void setVec3  (const std::string& name, const glm::vec3&)  const;
    void setVec4  (const std::string& name, const glm::vec4&)  const;
    void setMat4  (const std::string& name, const glm::mat4&)  const;

private:
    GLuint  m_id = 0;
    mutable std::unordered_map<std::string, GLint> m_locationCache;

    static std::string loadFile(const std::string& path);
    static GLuint compileShader(GLenum type, const std::string& src);
    GLint  getUniformLocation(const std::string& name) const;
};
