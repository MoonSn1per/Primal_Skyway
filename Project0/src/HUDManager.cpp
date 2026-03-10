/*
 * HUDManager.cpp
 * 
 * Gestão da interface gráfica:
 * - Menus (principal, seleção de skin, seleção de nível)
 * - HUD do jogo (tempo, mortes, bananas)
 * - Mensagens temporárias
 * - Ecrã de vitória/derrota
 */

#include "../include/HUDManager.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <cstdio>

/**
 * @brief Construtor - inicializa todos os ponteiros e IDs a valores padrão
 */
HUDManager::HUDManager()
    : hudShader(nullptr), textRenderer(nullptr), // Ponteiros inicializados a null
      screenWidth(1280), screenHeight(800), // Resolução padrão
      hudVAO(0), hudVBO(0), // IDs OpenGL inicializados a 0
      modelLoc(0), viewLoc(0), projLoc(0), useTexLoc(0), texLoc(0), colorLoc(0) { // Localizações de uniforms
}

/**
 * @brief Destrutor - liberta recursos OpenGL (VAO e VBO)
 */
HUDManager::~HUDManager() {
    if (hudVAO != 0) {
        glDeleteVertexArrays(1, &hudVAO); // Apaga o Vertex Array Object
    }
    if (hudVBO != 0) {
        glDeleteBuffers(1, &hudVBO); // Apaga o Vertex Buffer Object
    }
}

/**
 * @brief Inicializa o HUD com as dimensões do ecrã
 * @param width Largura do ecrã
 * @param height Altura do ecrã
 */
void HUDManager::initialize(int width, int height) {
    // Guarda dimensões do ecrã para cálculos de posicionamento
    screenWidth = width;
    screenHeight = height;
    // Cria a geometria do quad (retângulo) usado para desenhar ícones
    setupQuad();
}

/**
 * @brief Cria geometria quad (retângulo) para desenhar elementos 2D
 * (VAO/VBO para ícones e elementos HUD)
 */
void HUDManager::setupQuad() {
    // Define vértices do quad: 6 vértices (2 triângulos)
    // Cada vértice: [x, y, z, u, v] (posição + coordenadas de textura)
    float hudQuad[] = {
        -0.5f, -0.5f, 0.0f,  0.0f, 1.0f, // Inferior esquerdo
         0.5f, -0.5f, 0.0f,  1.0f, 1.0f, // Inferior direito
         0.5f,  0.5f, 0.0f,  1.0f, 0.0f, // Superior direito
         0.5f,  0.5f, 0.0f,  1.0f, 0.0f, // Superior direito (2º triângulo)
        -0.5f,  0.5f, 0.0f,  0.0f, 0.0f, // Superior esquerdo
        -0.5f, -0.5f, 0.0f,  0.0f, 1.0f  // Inferior esquerdo (2º triângulo)
    };
    
    glGenVertexArrays(1, &hudVAO); // Gera VAO
    glGenBuffers(1, &hudVBO); // Gera VBO
    glBindVertexArray(hudVAO); // Ativa VAO
    glBindBuffer(GL_ARRAY_BUFFER, hudVBO); // Ativa VBO
    // Envia dados dos vértices para a GPU
    glBufferData(GL_ARRAY_BUFFER, sizeof(hudQuad), hudQuad, GL_STATIC_DRAW);
    // Atributo 0: posição (3 floats: x, y, z)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // Atributo 1: coordenadas de textura (2 floats: u, v)
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0); // Desativa VAO
}

/**
 * @brief Define o shader usado para renderizar elementos do HUD
 * @param shader Ponteiro para o shader
 */
void HUDManager::setShader(Shader* shader) {
    hudShader = shader; // Guarda ponteiro para o shader
    setupUniforms(); // Configura as localizações dos uniforms
}

/**
 * @brief Define o renderizador de texto usado para mostrar informações
 * @param renderer Ponteiro para o TextRenderer
 */
void HUDManager::setTextRenderer(TextRenderer* renderer) {
    textRenderer = renderer; // Guarda ponteiro para o TextRenderer
}

/**
 * @brief Obtém e guarda as localizações de todos os uniforms do shader
 * (model, view, projection, useTex, tex, color)
 */
void HUDManager::setupUniforms() {
    if (!hudShader) return; // Verifica se o shader está definido
    
    // Obtém localização de cada uniform pelo nome
    modelLoc = glGetUniformLocation(hudShader->ID, "model"); // Matriz de modelo
    viewLoc = glGetUniformLocation(hudShader->ID, "view"); // Matriz de vista
    projLoc = glGetUniformLocation(hudShader->ID, "projection"); // Matriz de projeção
    useTexLoc = glGetUniformLocation(hudShader->ID, "useTex"); // Flag para usar textura
    texLoc = glGetUniformLocation(hudShader->ID, "tex"); // Sampler de textura
    colorLoc = glGetUniformLocation(hudShader->ID, "color"); // Cor sólida
    
    hudShader->use(); // Ativa o shader
    glUniform1i(texLoc, 0); // Define que a textura usa a unidade 0
}

/**
 * @brief Atualiza as dimensões do ecrã quando a janela é redimensionada
 * @param width Nova largura
 * @param height Nova altura
 */
void HUDManager::updateScreenSize(int width, int height) {
    screenWidth = width; // Atualiza largura
    screenHeight = height; // Atualiza altura
}

/**
 * @brief Renderiza ícones de banana no canto superior esquerdo (contador de bananas coletadas)
 * @param count Número de bananas
 * @param bananaTexture ID da textura da banana
 * @param hasTexture True se a textura está carregada
 */
void HUDManager::renderBananaIcons(int count, unsigned int bananaTexture, bool hasTexture) {
    if (count <= 0 || !hudShader) return; // Verifica se há bananas e shader válido
    
    hudShader->use(); // Ativa o shader do HUD
    
    // Cria projeção ortográfica 2D (coordenadas de ecrã)
    glm::mat4 hudProj = glm::ortho(0.0f, (float)screenWidth, 0.0f, (float)screenHeight);
    glm::mat4 hudView = glm::mat4(1.0f); // Matriz de vista identidade (sem transformação)
    // Envia matrizes para o shader
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(hudView));
    glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(hudProj));
    
    // Configura textura ou cor sólida
    if (hasTexture) {
        glActiveTexture(GL_TEXTURE0); // Ativa unidade de textura 0
        glBindTexture(GL_TEXTURE_2D, bananaTexture); // Ativa textura da banana
        glUniform1i(useTexLoc, 1); // Diz ao shader para usar textura
    } else {
        glUniform1i(useTexLoc, 0); // Diz ao shader para usar cor sólida
        glUniform3f(colorLoc, 1.0f, 0.85f, 0.0f); // Cor amarelo-dourado
    }
    
    // Calcula dimensões e espaçamento dos ícones (responsivo ao tamanho do ecrã)
    const float margin = screenHeight * 0.015f; // Margem de 1.5% da altura
    const float iconSize = screenHeight * 0.04f; // Tamanho de 4% da altura
    const float spacing = iconSize * 0.2f; // Espaço entre ícones (20% do tamanho)
    
    // Desenha cada ícone de banana horizontalmente
    for (int i = 0; i < count; ++i) {
        // Calcula posição X (esquerda para direita)
        float x = margin + i * (iconSize + spacing);
        // Calcula posição Y (topo do ecrã)
        float y = (float)screenHeight - margin - iconSize;
        // Posição centralizada do ícone (o quad vai de -0.5 a 0.5)
        glm::vec3 pos = glm::vec3(x + iconSize*0.5f, y + iconSize*0.5f, 0.0f);
        // Matriz de modelo: translação para a posição
        glm::mat4 modelHUD = glm::translate(glm::mat4(1.0f), pos);
        // Escala o quad unitário para o tamanho do ícone
        modelHUD = glm::scale(modelHUD, glm::vec3(iconSize));
        // Envia matriz de modelo para o shader
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelHUD));
        glBindVertexArray(hudVAO); // Ativa o VAO do quad
        glDisable(GL_DEPTH_TEST); // Desativa teste de profundidade (2D sempre no topo)
        glDrawArrays(GL_TRIANGLES, 0, 6); // Desenha os 6 vértices (2 triângulos)
        glEnable(GL_DEPTH_TEST); // Reativa teste de profundidade
    }
    
    // Desativa textura se foi usada
    if (hasTexture) {
        glBindTexture(GL_TEXTURE_2D, 0);
    }
}

/**
 * @brief Renderiza o cronómetro do nível no canto superior direito
 * @param elapsedTime Tempo decorrido em segundos
 */
void HUDManager::renderTimer(float elapsedTime) {
    if (!textRenderer) return; // Verifica se o TextRenderer está disponível
    
    // Converte tempo em segundos para formato MM:SS
    int minutes = (int)elapsedTime / 60; // Minutos inteiros
    int seconds = (int)elapsedTime % 60; // Segundos restantes
    char timeBuffer[32];
    // Formata string com segundos sempre em 2 dígitos (%02d)
    snprintf(timeBuffer, sizeof(timeBuffer), "TIME: %d:%02d", minutes, seconds);
    // Desenha texto no canto superior direito (200px da borda, 10px do topo)
    textRenderer->renderText(timeBuffer, screenWidth - 200.0f, 10.0f, 2.0f, glm::vec3(1.0f, 1.0f, 1.0f));
}

/**
 * @brief Renderiza mensagens temporárias no centro do ecrã (com fade in/out)
 * @param message Texto da mensagem
 * @param messageAge Tempo desde que a mensagem apareceu
 * @param messageDuration Duração total da mensagem
 */
void HUDManager::renderMessage(const std::string& message, float messageAge, float messageDuration) {
    if (message.empty() || !textRenderer) return; // Verifica se há mensagem e renderer
    if (messageAge >= messageDuration) return; // Mensagem expirou
    
    float alpha = 1.0f; // Opacidade (1.0 = totalmente visível)
    
    // Fade in: primeiros 0.3 segundos
    if (messageAge < 0.3f) {
        alpha = messageAge / 0.3f; // Gradualmente de 0.0 a 1.0
    // Fade out: últimos 0.5 segundos
    } else if (messageAge > messageDuration - 0.5f) {
        alpha = (messageDuration - messageAge) / 0.5f; // Gradualmente de 1.0 a 0.0
    }
    
    // Cor e tamanho padrão
    glm::vec3 messageColor = glm::vec3(1.0f, 1.0f, 1.0f);
    float messageScale = 4.0f;
    
    // Define cor e tamanho baseado no tipo de mensagem
    if (message.find("YOU DIED") != std::string::npos) {
        messageColor = glm::vec3(1.0f, 0.0f, 0.0f) * alpha; // Vermelho (morte)
        messageScale = 5.0f; // Maior que outras mensagens
    } else if (message.find("COMPLETED") != std::string::npos) {
        messageColor = glm::vec3(0.0f, 1.0f, 0.0f) * alpha; // Verde (sucesso)
        messageScale = 4.5f;
    } else if (message.find("START") != std::string::npos) {
        messageColor = glm::vec3(0.0f, 1.0f, 1.0f) * alpha; // Ciano (início)
        messageScale = 4.5f;
    } else if (message.find("RESET") != std::string::npos) {
        messageColor = glm::vec3(1.0f, 0.8f, 0.0f) * alpha; // Laranja (reset)
        messageScale = 3.5f;
    }
    
    // Desenha sombra preta ligeiramente abaixo (efeito de profundidade)
    textRenderer->renderTextCentered(message, screenHeight / 2.0f - 48.0f, messageScale, glm::vec3(0.0f, 0.0f, 0.0f) * 0.5f);
    // Desenha texto principal por cima da sombra
    textRenderer->renderTextCentered(message, screenHeight / 2.0f - 50.0f, messageScale, messageColor);
}

/**
 * @brief Renderiza informações de progressão de níveis
 * @param currentLevel Nível atual
 * @param maxLevels Número total de níveis
 * @param levelCompleted True se o nível foi concluído
 * @param gameFinished True se o jogo terminou
 */
void HUDManager::renderLevelInfo(int currentLevel, int maxLevels, bool levelCompleted, bool gameFinished) {
    if (!textRenderer) return; // Verifica se o TextRenderer está disponível
    
    // Se completou o nível mas ainda há mais níveis
    if (levelCompleted && currentLevel < maxLevels) {
        // Mostra instruções para avançar (perto do topo do ecrã)
        textRenderer->renderTextCentered("PRESS N FOR NEXT LEVEL", screenHeight - 100.0f, 2.0f, glm::vec3(1.0f, 1.0f, 0.0f));
    // Se completou todos os níveis do jogo
    } else if (gameFinished) {
        // Mostra mensagem de vitória final (centro do ecrã)
        textRenderer->renderTextCentered("ALL LEVELS COMPLETED!", screenHeight / 2.0f + 50.0f, 3.0f, glm::vec3(1.0f, 0.8f, 0.0f));
    }
}
