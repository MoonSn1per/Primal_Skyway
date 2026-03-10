/**
 * @file Shader.cpp
 * @brief Implementação da gestão de programas de shader OpenGL.
 *
 * Responsável por:
 *  - Carregamento de ficheiros vertex/fragment shader
 *  - Compilação e linkagem
 *  - Interface para definir uniforms (matrizes, vetores, valores)
 *
 * Todas as funções estão documentadas em formato Doxygen em português de Portugal.
 */

#include "../include/Shader.h"
#include <GL/glew.h>
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>
#include <iostream>

/**
 * @brief Construtor: carrega, compila e linka shaders.
 *
 * Lê os ficheiros de vertex e fragment shader, compila-os e cria o programa OpenGL.
 *
 * @param vertexPath Caminho para o ficheiro do vertex shader.
 * @param fragmentPath Caminho para o ficheiro do fragment shader.
 */
Shader::Shader(const char* vertexPath, const char* fragmentPath) {
    std::string vertexCode;
    std::string fragmentCode;
    std::ifstream vShaderFile;
    std::ifstream fShaderFile;
    
    try {
        vShaderFile.open(vertexPath);
        fShaderFile.open(fragmentPath);
        std::stringstream vShaderStream, fShaderStream;
        
        vShaderStream << vShaderFile.rdbuf();
        fShaderStream << fShaderFile.rdbuf();
        
        vShaderFile.close();
        fShaderFile.close();
        
        vertexCode = vShaderStream.str();
        fragmentCode = fShaderStream.str();
    }
    catch (std::ifstream::failure& e) {
        std::cerr << "ERROR::SHADER::FILE_NOT_SUCCESSFULLY_READ" << std::endl;
    }
    
    const char* vShaderCode = vertexCode.c_str();
    const char* fShaderCode = fragmentCode.c_str();
    
    unsigned int vertex, fragment;
    
    vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vShaderCode, NULL);
    glCompileShader(vertex);
    checkCompileErrors(vertex, "VERTEX");
    
    fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fShaderCode, NULL);
    glCompileShader(fragment);
    checkCompileErrors(fragment, "FRAGMENT");
    
    ID = glCreateProgram();
    glAttachShader(ID, vertex);
    glAttachShader(ID, fragment);
    glLinkProgram(ID);
    checkCompileErrors(ID, "PROGRAM");
    
    glDeleteShader(vertex);
    glDeleteShader(fragment);
}

/**
 * @brief Destrutor: liberta recursos OpenGL associados ao shader.
 */
Shader::~Shader() {
    glDeleteProgram(ID);
}

/**
 * @brief Ativa este shader para uso (glUseProgram).
 */
void Shader::use() {
    glUseProgram(ID);
}

/**
 * @brief Define uniform mat4 no shader (matrizes Model/View/Projection).
 * @param name Nome do uniform no shader.
 * @param mat Matriz 4x4 a enviar para o shader.
 */
void Shader::setMat4(const std::string &name, const glm::mat4 &mat) const {
    glUniformMatrix4fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, glm::value_ptr(mat));
}

/**
 * @brief Define uniform vec3 no shader (cores, posições, direções).
 * @param name Nome do uniform no shader.
 * @param value Vetor 3D a enviar para o shader.
 */
void Shader::setVec3(const std::string &name, const glm::vec3 &value) const {
    glUniform3fv(glGetUniformLocation(ID, name.c_str()), 1, glm::value_ptr(value));
}

/**
 * @brief Define uniform int no shader (flags, índices de textura).
 * @param name Nome do uniform no shader.
 * @param value Valor inteiro a enviar para o shader.
 */
void Shader::setInt(const std::string &name, int value) const {
    glUniform1i(glGetUniformLocation(ID, name.c_str()), value);
}

/**
 * @brief Define uniform float no shader (tempo, escalas, opacidades).
 * @param name Nome do uniform no shader.
 * @param value Valor float a enviar para o shader.
 */
void Shader::setFloat(const std::string &name, float value) const {
    glUniform1f(glGetUniformLocation(ID, name.c_str()), value);
}

/**
 * @brief Verifica erros de compilação e linkagem de shader e imprime mensagem.
 *
 * @param shader ID do shader ou programa.
 * @param type Tipo de shader (VERTEX, FRAGMENT, PROGRAM).
 */
void Shader::checkCompileErrors(unsigned int shader, std::string type) {
    int success;
    char infoLog[1024];
    if (type != "PROGRAM") {
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(shader, 1024, NULL, infoLog);
            std::cerr << "ERROR::SHADER_COMPILATION_ERROR of type: " << type << "\n" << infoLog << std::endl;
        }
    }
    else {
        glGetProgramiv(shader, GL_LINK_STATUS, &success);
        if (!success) {
            glGetProgramInfoLog(shader, 1024, NULL, infoLog);
            std::cerr << "ERROR::PROGRAM_LINKING_ERROR of type: " << type << "\n" << infoLog << std::endl;
        }
    }
}
