#include "Shader.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <glad/glad.h>

Shader::Shader(const std::string& filepath)
{
    ShaderProgramSource source = ParseShader(filepath);
    GLuint vs = CompileShader(GL_VERTEX_SHADER, source.VertexSource);
    GLuint fs = CompileShader(GL_FRAGMENT_SHADER, source.FragmentSource);

    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    GLint isLinked = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &isLinked);
    if (isLinked == GL_FALSE) {
        GLint maxLength = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &maxLength);
        std::vector<GLchar> infoLog(maxLength);
        glGetProgramInfoLog(program, maxLength, &maxLength, infoLog.data());
        std::cerr << "[Shader] Linker error in '" << filepath << "':\n"
                  << infoLog.data() << std::endl;
        glDeleteProgram(program);
        glDeleteShader(vs);
        glDeleteShader(fs);
        m_RendererID = 0;
        return;
    }

    glDetachShader(program, vs);
    glDetachShader(program, fs);
    glDeleteShader(vs);
    glDeleteShader(fs);

    m_RendererID = program;
}

Shader::~Shader()
{
    if (m_RendererID != 0)
        glDeleteProgram(m_RendererID);
}

void Shader::Bind() const
{
    glUseProgram(m_RendererID);
}

void Shader::Unbind() const
{
    glUseProgram(0);
}

GLint Shader::GetUniformLocation(const std::string& name)
{
    return glGetUniformLocation(m_RendererID, name.c_str());
}

void Shader::SetUniform1i(const std::string& name, int value)
{
    GLint loc = GetUniformLocation(name);
    if (loc != -1)
        glUniform1i(loc, value);
}

void Shader::SetUniform4f(const std::string& name, const glm::vec4& value)
{
    GLint loc = GetUniformLocation(name);
    if (loc != -1)
        glUniform4f(loc, value.r, value.g, value.b, value.a);
}

void Shader::SetUniform3f(const std::string& name, const glm::vec3& value)
{
    GLint loc = GetUniformLocation(name);
    if (loc != -1)
        glUniform3f(loc, value.r, value.g, value.b);
}

void Shader::SetUniformMat4f(const std::string& name, const glm::mat4& matrix)
{
    GLint loc = GetUniformLocation(name);
    if (loc != -1)
        glUniformMatrix4fv(loc, 1, GL_FALSE, &matrix[0][0]);
}

GLuint Shader::CompileShader(GLenum type, const std::string& source)
{
    GLuint id = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(id, 1, &src, nullptr);
    glCompileShader(id);

    GLint isCompiled = 0;
    glGetShaderiv(id, GL_COMPILE_STATUS, &isCompiled);
    if (isCompiled == GL_FALSE) {
        GLint maxLength = 0;
        glGetShaderiv(id, GL_INFO_LOG_LENGTH, &maxLength);
        std::vector<GLchar> infoLog(maxLength);
        glGetShaderInfoLog(id, maxLength, &maxLength, infoLog.data());
        std::cerr << "[Shader] Compile error:\n" << infoLog.data() << std::endl;
        glDeleteShader(id);
        return 0;
    }
    return id;
}

ShaderProgramSource Shader::ParseShader(const std::string& filepath)
{
    std::ifstream stream(filepath);
    if (!stream) {
        std::cerr << "Error: Could not open shader file '" << filepath << "'" << std::endl;
        return {"", ""};
    }

    enum class ShaderType { NONE = -1, VERTEX = 0, FRAGMENT = 1 } type = ShaderType::NONE;
    std::string line;
    std::stringstream ss[2];

    while (std::getline(stream, line)) {
        size_t pos = line.find("#shader");
        if (pos != std::string::npos) {
            if (line.find("vertex", pos) != std::string::npos)
                type = ShaderType::VERTEX;
            else if (line.find("fragment", pos) != std::string::npos)
                type = ShaderType::FRAGMENT;
        } else if (type != ShaderType::NONE) {
            ss[static_cast<int>(type)] << line << "\n";
        }
    }

    return { ss[0].str(), ss[1].str() };
}
