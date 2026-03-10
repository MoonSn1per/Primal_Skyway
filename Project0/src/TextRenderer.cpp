
/**
 * @file TextRenderer.cpp
 * @brief Sistema de renderização de texto 2D com bitmap font personalizado.
 * @details Utiliza uma fonte 5x7 pixels para todos os caracteres ASCII imprimíveis (32-127).
 * O texto é sempre renderizado por cima de todos os outros elementos (sem teste de profundidade).
 */

#include "../include/TextRenderer.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstring>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>


/**
 * @brief Construtor padrão.
 * @details Inicializa todos os recursos OpenGL a 0 e define dimensões padrão do ecrã.
 */
TextRenderer::TextRenderer() 
        : VAO(0), VBO(0), shaderProgram(0), fontTexture(0), 
            screenWidth(800), screenHeight(600) {
}


/**
 * @brief Destrutor.
 * @details Liberta todos os recursos OpenGL associados ao renderizador de texto.
 */
TextRenderer::~TextRenderer() {
    cleanup();
}

/**
 * @brief Compila e linka shaders a partir de ficheiros.
 * @param vertexPath Caminho para o ficheiro do vertex shader.
 * @param fragmentPath Caminho para o ficheiro do fragment shader.
 * @return ID do programa shader compilado, ou 0 em caso de erro.
 */
unsigned int compileShaderFromFiles(const char* vertexPath, const char* fragmentPath) {
    // Lê o código dos ficheiros
    std::ifstream vFile(vertexPath);
    std::ifstream fFile(fragmentPath);
    
    if (!vFile.is_open() || !fFile.is_open()) {
        std::cerr << "Erro ao abrir ficheiros de shader: " << vertexPath << " ou " << fragmentPath << std::endl;
        return 0;
    }
    
    std::stringstream vStream, fStream;
    vStream << vFile.rdbuf();
    fStream << fFile.rdbuf();
    
    std::string vertexCode = vStream.str();
    std::string fragmentCode = fStream.str();
    
    const char* vShaderCode = vertexCode.c_str();
    const char* fShaderCode = fragmentCode.c_str();
    
    // Compila vertex shader
    unsigned int vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vShaderCode, NULL);
    glCompileShader(vertex);
    
    int success;
    char infoLog[512];
    glGetShaderiv(vertex, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vertex, 512, NULL, infoLog);
        std::cerr << "Text Vertex Shader Compilation Failed:\n" << infoLog << std::endl;
        return 0;
    }
    
    // Compila fragment shader
    unsigned int fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fShaderCode, NULL);
    glCompileShader(fragment);
    
    glGetShaderiv(fragment, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragment, 512, NULL, infoLog);
        std::cerr << "Text Fragment Shader Compilation Failed:\n" << infoLog << std::endl;
        return 0;
    }
    
    // Linka o programa
    unsigned int program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(program, 512, NULL, infoLog);
        std::cerr << "Text Shader Program Linking Failed:\n" << infoLog << std::endl;
        return 0;
    }
    
    // Apaga os shaders (já não são necessários após linking)
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    
    return program;
}


/**
 * @brief Inicializa o renderizador de texto.
 * @param width Largura do ecrã.
 * @param height Altura do ecrã.
 * @return true se a inicialização for bem-sucedida, false caso contrário.
 */
bool TextRenderer::initialize(int width, int height) {
    // Guarda as dimensões do ecrã para cálculos de projeção ortográfica
    screenWidth = width;
    screenHeight = height;
    
    // Cria o shader de texto a partir dos ficheiros externos
    shaderProgram = compileShaderFromFiles("shaders/text_vertex.glsl", "shaders/text_fragment.glsl");
    if (shaderProgram == 0) {
        std::cerr << "Failed to compile text shader" << std::endl;
        return false;
    }
    
    // Cria a textura do bitmap font com todos os caracteres ASCII
    createFontTexture();
    
    // Configura VAO/VBO para quads de texto dinâmicos
    glGenVertexArrays(1, &VAO); // Gera o Vertex Array Object
    glGenBuffers(1, &VBO); // Gera o Vertex Buffer Object
    glBindVertexArray(VAO); // Ativa o VAO
    glBindBuffer(GL_ARRAY_BUFFER, VBO); // Ativa o VBO
    // Aloca memória para 6 vértices (2 triângulos) com 4 componentes cada (x, y, u, v)
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, NULL, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0); // Ativa o atributo 0 (posição + coordenadas de textura)
    // Define o layout: 4 floats por vértice (xy = posição, zw = texcoords)
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);
    glBindVertexArray(0); // Desativa o VAO
    glBindBuffer(GL_ARRAY_BUFFER, 0); // Desativa o VBO
    
    return true;
}


/**
 * @brief Atualiza as dimensões do ecrã.
 * @param width Nova largura do ecrã.
 * @param height Nova altura do ecrã.
 */
void TextRenderer::updateScreenSize(int width, int height) {
    // Atualiza as dimensões do ecrã quando a janela é redimensionada
    screenWidth = width;
    screenHeight = height;
}

/**
 * @brief Cria a textura do bitmap font para os caracteres ASCII.
 * @details Gera uma textura OpenGL com todos os caracteres imprimíveis (32-127) usando uma fonte 5x7.
 */
void TextRenderer::createFontTexture() {
    // Cria uma textura bitmap 128x96 para fonte ASCII (caracteres 32-127)
    const int TEXTURE_WIDTH = 128;  // 16 caracteres * 8 pixels de largura
    const int TEXTURE_HEIGHT = 96;  // 6 linhas * 16 pixels de altura
    
    // Aloca memória para os dados da textura (1 byte por pixel, grayscale)
    unsigned char* fontData = new unsigned char[TEXTURE_WIDTH * TEXTURE_HEIGHT];
    memset(fontData, 0, TEXTURE_WIDTH * TEXTURE_HEIGHT); // Inicializa tudo a 0 (preto/transparente)
    
    // Define padrões bitmap 5x7 para todos os caracteres ASCII imprimíveis (32-127)
    // Cada caracter é definido por 7 bytes, cada byte representa uma linha de 5 bits
    const unsigned char font5x7[][7] = {
        {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // 32: Space
        {0x04, 0x04, 0x04, 0x04, 0x00, 0x04, 0x00}, // 33: !
        {0x0A, 0x0A, 0x0A, 0x00, 0x00, 0x00, 0x00}, // 34: "
        {0x0A, 0x1F, 0x0A, 0x1F, 0x0A, 0x00, 0x00}, // 35: #
        {0x04, 0x0F, 0x14, 0x0E, 0x05, 0x1E, 0x04}, // 36: $
        {0x18, 0x19, 0x02, 0x04, 0x08, 0x13, 0x03}, // 37: %
        {0x0C, 0x12, 0x14, 0x08, 0x15, 0x12, 0x0D}, // 38: &
        {0x0C, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00}, // 39: '
        {0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02}, // 40: (
        {0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08}, // 41: )
        {0x00, 0x0A, 0x04, 0x1F, 0x04, 0x0A, 0x00}, // 42: *
        {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00}, // 43: +
        {0x00, 0x00, 0x00, 0x00, 0x0C, 0x04, 0x08}, // 44: ,
        {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}, // 45: -
        {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C}, // 46: .
        {0x00, 0x01, 0x02, 0x04, 0x08, 0x10, 0x00}, // 47: /
        {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}, // 48: 0
        {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}, // 49: 1
        {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}, // 50: 2
        {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E}, // 51: 3
        {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}, // 52: 4
        {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}, // 53: 5
        {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}, // 54: 6
        {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}, // 55: 7
        {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}, // 56: 8
        {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}, // 57: 9
        {0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00}, // 58: :
        {0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x04, 0x08}, // 59: ;
        {0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02}, // 60: <
        {0x00, 0x00, 0x1F, 0x00, 0x1F, 0x00, 0x00}, // 61: =
        {0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08}, // 62: >
        {0x0E, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04}, // 63: ?
        {0x0E, 0x11, 0x01, 0x0D, 0x15, 0x15, 0x0E}, // 64: @
        {0x0E, 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11}, // 65: A
        {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}, // 66: B
        {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}, // 67: C
        {0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C}, // 68: D
        {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}, // 69: E
        {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}, // 70: F
        {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}, // 71: G
        {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}, // 72: H
        {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}, // 73: I
        {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C}, // 74: J
        {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}, // 75: K
        {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}, // 76: L
        {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}, // 77: M
        {0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11}, // 78: N
        {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, // 79: O
        {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}, // 80: P
        {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}, // 81: Q
        {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}, // 82: R
        {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}, // 83: S
        {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}, // 84: T
        {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, // 85: U
        {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}, // 86: V
        {0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A}, // 87: W
        {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}, // 88: X
        {0x11, 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04}, // 89: Y
        {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}, // 90: Z
        {0x0E, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0E}, // 91: [
        {0x00, 0x10, 0x08, 0x04, 0x02, 0x01, 0x00}, // 92: backslash
        {0x0E, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0E}, // 93: ]
        {0x04, 0x0A, 0x11, 0x00, 0x00, 0x00, 0x00}, // 94: ^
        {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F}, // 95: _
    };
    
    // Desenha cada caracter na textura do bitmap font
    for (int charCode = 32; charCode < 96; charCode++) {
        int charIndex = charCode - 32; // Índice no array (0-63 para ASCII 32-95)
        int row = charIndex / FONT_CHARS_PER_ROW; // Linha na textura (0-5)
        int col = charIndex % FONT_CHARS_PER_ROW; // Coluna na textura (0-15)
        int baseX = col * FONT_CHAR_WIDTH; // Posição X base na textura (em pixels)
        int baseY = row * FONT_CHAR_HEIGHT; // Posição Y base na textura (em pixels)
        
        // Desenha o caracter 5x7 pixel a pixel
        for (int y = 0; y < 7; y++) {
            unsigned char rowData = font5x7[charIndex][y]; // Dados de uma linha do caracter
            for (int x = 0; x < 5; x++) {
                // Verifica se o bit correspondente está ativo (pixel branco)
                if (rowData & (1 << (4 - x))) {
                    int px = baseX + x + 1; // Posição X final (+1 para margem)
                    int py = baseY + y + 4; // Posição Y final (+4 para margem superior)
                    // Verifica se está dentro dos limites da textura
                    if (px < TEXTURE_WIDTH && py < TEXTURE_HEIGHT) {
                        fontData[py * TEXTURE_WIDTH + px] = 255; // Define pixel como branco (opaco)
                    }
                }
            }
        }
    }
    
    // Cria a textura OpenGL a partir dos dados do bitmap
    glGenTextures(1, &fontTexture); // Gera um ID de textura
    glBindTexture(GL_TEXTURE_2D, fontTexture); // Ativa a textura
    // Envia os dados para a GPU (formato RED = 1 canal, grayscale)
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, TEXTURE_WIDTH, TEXTURE_HEIGHT, 
                 0, GL_RED, GL_UNSIGNED_BYTE, fontData);
    // Configura wrapping para não repetir (clamp to edge)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    // Configura filtros para manter pixels nítidos (sem blur)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    
    // Liberta a memória temporária dos dados da textura
    delete[] fontData;
}

/**
 * @brief Renderiza texto na posição especificada.
 * @param text Texto a renderizar.
 * @param x Posição X do texto.
 * @param y Posição Y do texto.
 * @param scale Escala do texto.
 * @param color Cor do texto (RGB).
 * @details O texto é sempre desenhado por cima dos restantes elementos (sem teste de profundidade).
 */
void TextRenderer::renderText(const std::string& text, float x, float y, float scale, glm::vec3 color) {
    // Desativa o teste de profundidade para texto aparecer sempre por cima
    glDisable(GL_DEPTH_TEST);
    
    // Ativa o shader de texto
    glUseProgram(shaderProgram);
    // Define a cor do texto via uniform
    glUniform3f(glGetUniformLocation(shaderProgram, "textColor"), color.x, color.y, color.z);
    glActiveTexture(GL_TEXTURE0); // Ativa a unidade de textura 0
    // Define qual unidade de textura usar (0)
    glUniform1i(glGetUniformLocation(shaderProgram, "text"), 0);
    
    // Cria matriz de projeção ortográfica (2D, coordenadas de ecrã)
    glm::mat4 projection = glm::ortho(0.0f, (float)screenWidth, (float)screenHeight, 0.0f);
    // Envia a matriz de projeção para o shader
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
    
    // Ativa a textura do font
    glBindTexture(GL_TEXTURE_2D, fontTexture);
    
    // Ativa o VAO
    glBindVertexArray(VAO);
    
    // Percorre cada caracter da string e desenha-o
    float xpos = x; // Posição X atual do cursor de texto
    for (size_t i = 0; i < text.length(); i++) {
        char c = text[i];
        if (c < 32 || c > 127) continue; // Ignora caracteres não imprimíveis
        
        int charIndex = c - 32; // Índice do caracter na textura (0-95)
        int row = charIndex / FONT_CHARS_PER_ROW; // Linha na textura (0-5)
        int col = charIndex % FONT_CHARS_PER_ROW; // Coluna na textura (0-15)
        
        // Calcula coordenadas de textura normalizadas (0.0 a 1.0)
        float texX = (float)col / FONT_CHARS_PER_ROW; // U inicial
        float texY = (float)row / 6.0f; // V inicial
        float texW = 1.0f / FONT_CHARS_PER_ROW; // Largura U do caracter
        float texH = 1.0f / 6.0f; // Altura V do caracter
        
        // Calcula dimensões do quad em pixels (escala aplicada)
        float w = FONT_CHAR_WIDTH * scale;
        float h = FONT_CHAR_HEIGHT * scale;
        
        // Cria vértices para este caracter (2 triângulos = 6 vértices)
        // Cada vértice tem: [posX, posY, texU, texV]
        float vertices[6][4] = {
            { xpos,     y + h,   texX,         texY + texH }, // Inferior esquerdo
            { xpos,     y,       texX,         texY },        // Superior esquerdo
            { xpos + w, y,       texX + texW,  texY },        // Superior direito
            
            { xpos,     y + h,   texX,         texY + texH }, // Inferior esquerdo
            { xpos + w, y,       texX + texW,  texY },        // Superior direito
            { xpos + w, y + h,   texX + texW,  texY + texH }  // Inferior direito
        };
        
        // Atualiza o VBO com os vértices deste caracter
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        
        // Desenha os 2 triângulos (quad)
        glDrawArrays(GL_TRIANGLES, 0, 6);
        
        // Avança o cursor para o próximo caracter
        xpos += w;
    }
    
    // Desativa VAO e textura
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    
    // Reativa o teste de profundidade
    glEnable(GL_DEPTH_TEST);
}


/**
 * @brief Renderiza texto centrado horizontalmente.
 * @param text Texto a renderizar.
 * @param y Posição Y do texto.
 * @param scale Escala do texto.
 * @param color Cor do texto (RGB).
 */
void TextRenderer::renderTextCentered(const std::string& text, float y, float scale, glm::vec3 color) {
    // Calcula a largura total do texto em pixels
    float textWidth = text.length() * FONT_CHAR_WIDTH * scale;
    // Calcula a posição X para centrar o texto horizontalmente
    float x = (screenWidth - textWidth) / 2.0f;
    // Desenha o texto centrado
    renderText(text, x, y, scale, color);
}


/**
 * @brief Liberta todos os recursos OpenGL associados ao renderizador de texto.
 */
void TextRenderer::cleanup() {
    // Liberta o VAO se existir
    if (VAO) glDeleteVertexArrays(1, &VAO);
    // Liberta o VBO se existir
    if (VBO) glDeleteBuffers(1, &VBO);
    // Liberta a textura do font se existir
    if (fontTexture) glDeleteTextures(1, &fontTexture);
    // Liberta o programa shader se existir
    if (shaderProgram) glDeleteProgram(shaderProgram);
    // Reset de todos os IDs para 0
    VAO = VBO = fontTexture = shaderProgram = 0;
}