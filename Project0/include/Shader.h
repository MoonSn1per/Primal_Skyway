// Diretiva pragma once: garante inclusão única (alternativa a include guards)
#pragma once
// Biblioteca para strings C++
#include <string>
// Biblioteca de matemática vetorial e matricial 3D
#include <glm/glm.hpp>

/**
 * @class Shader
 * @brief Encapsula a gestão de programas de shader OpenGL (vertex + fragment).
 *
 * Esta classe permite:
 *  - Carregar, compilar e linkar shaders a partir de ficheiros
 *  - Ativar o programa de shader
 *  - Definir uniforms (matrizes, vetores, inteiros, floats)
 *  - Verificar erros de compilação e linkagem
 */
class Shader
{
public:
    /**
     * @brief ID do programa de shader OpenGL (gerado por glCreateProgram).
     */
    unsigned int ID;

    /**
     * @brief Construtor: carrega, compila e linka shaders a partir de ficheiros.
     * @param vertexPath Caminho para o ficheiro do vertex shader.
     * @param fragmentPath Caminho para o ficheiro do fragment shader.
     */
    Shader(const char *vertexPath, const char *fragmentPath);

    /**
     * @brief Destrutor: liberta recursos OpenGL (glDeleteProgram).
     */
    ~Shader();

    /**
     * @brief Ativa este shader para uso (glUseProgram).
     */
    void use();

    /**
     * @brief Define uniform mat4 no shader (matrizes Model/View/Projection).
     * @param name Nome do uniform no shader.
     * @param mat Matriz 4x4 a enviar para o shader.
     */
    void setMat4(const std::string &name, const glm::mat4 &mat) const;

    /**
     * @brief Define uniform vec3 no shader (cores, posições, direções).
     * @param name Nome do uniform no shader.
     * @param value Vetor 3D a enviar para o shader.
     */
    void setVec3(const std::string &name, const glm::vec3 &value) const;

    /**
     * @brief Define uniform int no shader (flags, índices de textura).
     * @param name Nome do uniform no shader.
     * @param value Valor inteiro a enviar para o shader.
     */
    void setInt(const std::string &name, int value) const;

    /**
     * @brief Define uniform float no shader (tempo, escalas, opacidades).
     * @param name Nome do uniform no shader.
     * @param value Valor float a enviar para o shader.
     */
    void setFloat(const std::string &name, float value) const;

private:
    /**
     * @brief Verifica erros de compilação/linkagem de shader e imprime mensagem.
     * @param shader ID do shader ou programa.
     * @param type Tipo de shader (VERTEX, FRAGMENT, PROGRAM).
     */
    void checkCompileErrors(unsigned int shader, std::string type);
};
