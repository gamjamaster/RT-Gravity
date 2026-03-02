#include "shader.h"

#include <fstream>
#include <sstream>
#include <iostream>

#include <glm/gtc/type_ptr.hpp>

// ---- Construction / Destruction -----------------------------------------------

Shader::Shader(const std::string& vertPath, const std::string& fragPath) {
    std::string vertSrc = loadFile(vertPath);
    std::string fragSrc = loadFile(fragPath);
    if (vertSrc.empty() || fragSrc.empty()) return;

    GLuint vert = compileShader(GL_VERTEX_SHADER,   vertSrc);
    GLuint frag = compileShader(GL_FRAGMENT_SHADER, fragSrc);
    if (!vert || !frag) return;

    m_id = glCreateProgram();
    glAttachShader(m_id, vert);
    glAttachShader(m_id, frag);
    glLinkProgram(m_id);

    GLint ok = 0;
    glGetProgramiv(m_id, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(m_id, sizeof(log), nullptr, log);
        std::cerr << "[Shader] Link error (" << vertPath << " | " << fragPath << "):\n" << log << "\n";
        glDeleteProgram(m_id);
        m_id = 0;
    }

    glDeleteShader(vert);
    glDeleteShader(frag);
}

Shader::~Shader() {
    if (m_id) glDeleteProgram(m_id);
}

Shader::Shader(Shader&& o) noexcept : m_id(o.m_id) { o.m_id = 0; }
Shader& Shader::operator=(Shader&& o) noexcept {
    if (this != &o) { if (m_id) glDeleteProgram(m_id); m_id = o.m_id; o.m_id = 0; }
    return *this;
}

// ---- Bind / Unbind -------------------------------------------------------------

void Shader::bind()   const { glUseProgram(m_id); }
void Shader::unbind() const { glUseProgram(0); }

// ---- Uniform setters ----------------------------------------------------------

GLint Shader::getUniformLocation(const std::string& name) const {
    auto it = m_locationCache.find(name);
    if (it != m_locationCache.end()) return it->second;
    GLint loc = glGetUniformLocation(m_id, name.c_str());
    m_locationCache[name] = loc;
    return loc;
}

void Shader::setInt  (const std::string& n, int   v)            const { glUniform1i (getUniformLocation(n), v); }
void Shader::setFloat(const std::string& n, float v)            const { glUniform1f (getUniformLocation(n), v); }
void Shader::setBool (const std::string& n, bool  v)            const { glUniform1i (getUniformLocation(n), (int)v); }
void Shader::setVec2 (const std::string& n, const glm::vec2& v) const { glUniform2fv(getUniformLocation(n), 1, glm::value_ptr(v)); }
void Shader::setVec3 (const std::string& n, const glm::vec3& v) const { glUniform3fv(getUniformLocation(n), 1, glm::value_ptr(v)); }
void Shader::setVec4 (const std::string& n, const glm::vec4& v) const { glUniform4fv(getUniformLocation(n), 1, glm::value_ptr(v)); }
void Shader::setMat4 (const std::string& n, const glm::mat4& v) const { glUniformMatrix4fv(getUniformLocation(n), 1, GL_FALSE, glm::value_ptr(v)); }

// ---- Private helpers ----------------------------------------------------------

std::string Shader::loadFile(const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open()) {
        std::cerr << "[Shader] Cannot open: " << path << "\n";
        return "";
    }
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

GLuint Shader::compileShader(GLenum type, const std::string& src) {
    GLuint id  = glCreateShader(type);
    const char* c = src.c_str();
    glShaderSource(id, 1, &c, nullptr);
    glCompileShader(id);

    GLint ok = 0;
    glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(id, sizeof(log), nullptr, log);
        std::cerr << "[Shader] Compile error (type=" << type << "):\n" << log << "\n";
        glDeleteShader(id);
        return 0;
    }
    return id;
}
