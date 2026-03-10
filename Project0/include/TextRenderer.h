/**
 * @file TextRenderer.h
 * @brief Renderizador de texto 2D com bitmap font personalizado 5x7 pixels.
 *
 * Suporta caracteres ASCII imprimíveis (32-127).
 */

#ifndef TEXTRENDERER_H
#define TEXTRENDERER_H

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <string>

/**
 * @class TextRenderer
 * @brief Renderizador de texto 2D com bitmap font personalizado 5x7 pixels.
 *
 * Permite desenhar texto em qualquer posição do ecrã, com cor e escala configuráveis.
 * Suporta apenas caracteres ASCII imprimíveis (32-127).
 */
class TextRenderer {
public:
    /**
     * @brief Construtor: inicializa todos os recursos OpenGL a 0.
     */
    TextRenderer();

    /**
     * @brief Destrutor: liberta todos os recursos OpenGL.
     */
    ~TextRenderer();

    /**
     * @brief Inicializa shaders, VAO/VBO e cria a textura do font.
     * @param screenWidth Largura do ecrã em pixels.
     * @param screenHeight Altura do ecrã em pixels.
     * @return true se inicialização bem-sucedida, false caso contrário.
     */
    bool initialize(int screenWidth, int screenHeight);

    /**
     * @brief Atualiza as dimensões do ecrã quando a janela é redimensionada.
     * @param width Nova largura do ecrã.
     * @param height Nova altura do ecrã.
     */
    void updateScreenSize(int width, int height);

    /**
     * @brief Renderiza texto em coordenadas de ecrã (0,0 = topo-esquerdo).
     * @param text Texto a renderizar.
     * @param x Posição X em pixels.
     * @param y Posição Y em pixels.
     * @param scale Fator de escala do texto.
     * @param color Cor do texto (RGB).
     */
    void renderText(const std::string& text, float x, float y, float scale, glm::vec3 color);

    /**
     * @brief Renderiza texto centrado horizontalmente no ecrã.
     * @param text Texto a renderizar.
     * @param y Posição Y em pixels.
     * @param scale Fator de escala do texto.
     * @param color Cor do texto (RGB).
     */
    void renderTextCentered(const std::string& text, float y, float scale, glm::vec3 color);

    /**
     * @brief Liberta todos os recursos OpenGL (VAO, VBO, textura, shader).
     */
    void cleanup();

private:
    /**
     * @brief ID do Vertex Array Object para texto.
     */
    unsigned int VAO;
    /**
     * @brief ID do Vertex Buffer Object para texto.
     */
    unsigned int VBO;
    /**
     * @brief ID do programa shader de texto.
     */
    unsigned int shaderProgram;
    /**
     * @brief ID da textura do bitmap font.
     */
    unsigned int fontTexture;
    /**
     * @brief Largura do ecrã em pixels.
     */
    int screenWidth;
    /**
     * @brief Altura do ecrã em pixels.
     */
    int screenHeight;

    // ===================== Constantes do bitmap font =====================

    /**
     * @brief Largura de cada caracter na textura do font.
     */
    static const int FONT_CHAR_WIDTH = 8;
    /**
     * @brief Altura de cada caracter na textura do font.
     */
    static const int FONT_CHAR_HEIGHT = 16;
    /**
     * @brief Número de caracteres por linha na textura do font.
     */
    static const int FONT_CHARS_PER_ROW = 16;

    /**
     * @brief Cria a textura bitmap com todos os caracteres ASCII.
     */
    void createFontTexture();
};

#endif