/*
 * UIRenderer.cpp
 * 
 * Renderização de interface do utilizador e callbacks de entrada:
 * - Ecrãs de menu (principal, seleção de skin, seleção de nível)
 * - Ecrã de instruções
 * - Callbacks de janela (redimensionamento, rato)
 * - Animações de texto (pulsação, destaque)
 */

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <cmath>
#include <cstdio>
#include "../include/TextRenderer.h"
#include "../include/GameLogic.h"
#include "../include/UIRenderer.h"
#include "../include/Camera.h"

// Variáveis globais externas (definidas noutros ficheiros)
extern TextRenderer textRenderer;  // Sistema de renderização de texto
Camera* g_camera = nullptr;         // Ponteiro para câmara (para controlo de rato)

// Callback chamada quando a janela é redimensionada
// Ajusta viewport OpenGL para nova resolução
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    realWidth = width;    // Atualiza largura global
    realHeight = height;  // Atualiza altura global
    
    // Redefine viewport OpenGL para cobrir toda a janela
    glViewport(0, 0, width, height);
}

// Callback chamada quando o rato se move
// Controla câmara em modo primeira pessoa
void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    // Variáveis estáticas mantêm valores entre chamadas
    static bool firstMouse = true;          // Primeiro movimento do rato?
    static float lastX = 1280.0f / 2.0f;    // Última posição X
    static float lastY = 800.0f / 2.0f;     // Última posição Y
    
    // Na primeira vez, inicializa posição sem calcular offset
    // Evita salto brusco da câmara
    if (firstMouse) {
        lastX = (float)xpos;
        lastY = (float)ypos;
        firstMouse = false;
    }
    
    // Calcula quanto o rato se moveu desde a última frame
    float xoffset = (float)xpos - lastX;
    float yoffset = lastY - (float)ypos;  // Invertido: Y aumenta para baixo
    
    // Atualiza posição anterior
    lastX = (float)xpos;
    lastY = (float)ypos;
    
    // Só processa movimento em modo primeira pessoa
    if (!firstPersonMode) return;
    
    // Envia movimento para a câmara processar
    if (g_camera) {
        g_camera->processMouseMovement(xoffset, yoffset);
    }
}

// Renderiza ecrã de seleção de skin (personagem)
void renderSkinSelect(float time) {
    // Limpa ecrã com cor de fundo azul escuro
    glClearColor(0.08f, 0.1f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Título do ecrã
    textRenderer.renderTextCentered("SELECIONE A SKIN", realHeight / 2.0f - 280.0f, 5.0f, glm::vec3(0.2f, 0.8f, 1.0f));
    
    // Posição inicial e espaçamento entre opções
    float startY = realHeight / 2.0f - 180.0f;
    float lineHeight = 50.0f;
    
    // Desenha cada skin disponível
    for (size_t i = 0; i < availableSkins.size(); i++) {
        float yPos = startY + i * lineHeight;
        
        // Opção selecionada fica amarela, outras cinzas
        glm::vec3 color = ((int)i == skinSelectedOption) ? glm::vec3(1.0f, 1.0f, 0.0f) : glm::vec3(0.8f, 0.8f, 0.8f);
        float scale = 2.5f;
        
        // Animação de pulsação na opção selecionada
        if ((int)i == skinSelectedOption) {
            float pulse = 0.9f + 0.1f * sinf(time * 5.0f);  // Oscila entre 0.9 e 1.0
            color *= pulse;
        }
        
        // Nome da skin
        std::string skinText = availableSkins[i].name;
        
        // Marca skin atualmente em uso com *
        if ((int)i == currentSkinIndex) {
            skinText += " *";
        }
        
        // Adiciona setas > < na opção selecionada
        if ((int)i == skinSelectedOption) {
            skinText = ">  " + skinText + "  <";
        }
        
        textRenderer.renderTextCentered(skinText.c_str(), yPos, scale, color);
    }
    
    // Instruções de controlo no fundo do ecrã
    textRenderer.renderTextCentered("SETAS - NAVEGAR | ENTER - SELECIONAR", realHeight - 70.0f, 2.0f, glm::vec3(0.5f, 1.0f, 0.5f));
    textRenderer.renderTextCentered("ESC - VOLTAR", realHeight - 40.0f, 2.0f, glm::vec3(0.5f, 1.0f, 0.5f));
}

// Renderiza menu principal do jogo
void renderMenu(float time) {
    // Limpa ecrã com cor de fundo azul escuro
    glClearColor(0.08f, 0.1f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Título do jogo com efeito de sombra (desenha duas vezes)
    textRenderer.renderTextCentered("3D PLATFORMER", realHeight / 2.0f - 200.0f, 6.0f, glm::vec3(0.2f, 0.8f, 1.0f));
    textRenderer.renderTextCentered("3D PLATFORMER", realHeight / 2.0f - 202.0f, 6.0f, glm::vec3(0.0f, 0.0f, 0.0f) * 0.5f);  // Sombra
    
    // Opções do menu
    const char* menuOptions[] = {"JOGAR", "SKINS", "INSTRUCOES", "SAIR"};
    const int MENU_OPTIONS = 4;
    
    // Posição inicial e espaçamento
    float startY = realHeight / 2.0f - 50.0f;
    float spacing = 60.0f;
    
    // Desenha cada opção do menu
    for (int i = 0; i < MENU_OPTIONS; i++) {
        float yPos = startY + i * spacing;
        
        // Opção selecionada fica amarela e maior
        glm::vec3 color = (i == menuSelectedOption) ? glm::vec3(1.0f, 1.0f, 0.0f) : glm::vec3(0.8f, 0.8f, 0.8f);
        float scale = (i == menuSelectedOption) ? 3.5f : 3.0f;
        
        // Animação de pulsação na opção selecionada
        if (i == menuSelectedOption) {
            float pulse = 0.9f + 0.1f * sinf(time * 5.0f);
            color *= pulse;
        }
        
        // Desenha setas laterais na opção selecionada
        if (i == menuSelectedOption) {
            textRenderer.renderText(">", realWidth / 2.0f - 250.0f, yPos, scale, color);  // Seta esquerda
            textRenderer.renderText("<", realWidth / 2.0f + 180.0f, yPos, scale, color);  // Seta direita
        }
        
        // Desenha texto da opção centrado
        textRenderer.renderTextCentered(menuOptions[i], yPos, scale, color);
    }
}

// Renderiza ecrã de seleção de nível
void renderLevelSelect(float time) {
    // Limpa ecrã com cor de fundo azul escuro
    glClearColor(0.08f, 0.1f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Título com efeito de sombra
    textRenderer.renderTextCentered("SELECIONE O NIVEL", realHeight / 2.0f - 250.0f, 5.0f, glm::vec3(0.2f, 0.8f, 1.0f));
    textRenderer.renderTextCentered("SELECIONE O NIVEL", realHeight / 2.0f - 252.0f, 5.0f, glm::vec3(0.0f, 0.0f, 0.0f) * 0.5f);  // Sombra
    
    // Posição inicial e espaçamento entre níveis
    float startY = realHeight / 2.0f - 150.0f;
    float spacing = 55.0f;
    
    // Desenha cada nível disponível
    for (int i = 0; i < MAX_LEVELS; i++) {
        float yPos = startY + i * spacing;
        
        // Nível selecionado fica amarelo e maior
        glm::vec3 color = (i == levelSelectedOption) ? glm::vec3(1.0f, 1.0f, 0.0f) : glm::vec3(0.8f, 0.8f, 0.8f);
        float scale = (i == levelSelectedOption) ? 3.5f : 3.0f;
        
        // Animação de pulsação no nível selecionado
        if (i == levelSelectedOption) {
            float pulse = 0.9f + 0.1f * sinf(time * 5.0f);
            color *= pulse;
        }
        
        // Cria texto: "NIVEL X - NOME"
        char levelText[64];
        if (i == MAX_LEVELS - 1) {
        snprintf(levelText, sizeof(levelText), "NIVEL EXTRA - %s", levelConfigs[i].levelName.c_str());
        } else {
            snprintf(levelText, sizeof(levelText), "NIVEL %d - %s", i + 1, levelConfigs[i].levelName.c_str());
        }
        // Desenha seta no nível selecionado
        if (i == levelSelectedOption) {
            textRenderer.renderText(">", realWidth / 2.0f - 400.0f, yPos, scale, color);
        }
        
        textRenderer.renderTextCentered(levelText, yPos, scale, color);
    }
}

// Renderiza ecrã de instruções do jogo
void renderInstructions() {
    // Limpa ecrã com cor de fundo azul escuro
    glClearColor(0.08f, 0.1f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Título
    textRenderer.renderTextCentered("COMO JOGAR", realHeight / 2.0f - 320.0f, 5.0f, glm::vec3(0.2f, 0.8f, 1.0f));
    
    // Posição inicial e espaçamento
    float startY = realHeight / 2.0f - 220.0f;
    float lineHeight = 45.0f;
    int line = 0;  // Contador de linhas
    
    // Controlos de movimento (amarelo)
    textRenderer.renderTextCentered("W A S D - MOVIMENTO", startY + (line++) * lineHeight, 2.5f, glm::vec3(1.0f, 1.0f, 0.5f));
    textRenderer.renderTextCentered("ESPACO - SALTAR", startY + (line++) * lineHeight, 2.5f, glm::vec3(1.0f, 1.0f, 0.5f));
    
    line++;  // Linha em branco
    
    // Controlos de câmara (ciano)
    textRenderer.renderTextCentered("MOUSE - CAMERA", startY + (line++) * lineHeight, 2.5f, glm::vec3(0.5f, 1.0f, 1.0f));
    textRenderer.renderTextCentered("V - MUDAR VISTA", startY + (line++) * lineHeight, 2.5f, glm::vec3(0.5f, 1.0f, 1.0f));
    
    line++;  // Linha em branco
    
    // Outros controlos (vermelho/rosa)
    textRenderer.renderTextCentered("R - REINICIAR", startY + (line++) * lineHeight, 2.5f, glm::vec3(1.0f, 0.5f, 0.5f));
    textRenderer.renderTextCentered("N - PROXIMO NIVEL", startY + (line++) * lineHeight, 2.5f, glm::vec3(1.0f, 0.5f, 0.5f));
    textRenderer.renderTextCentered("ESC - MENU", startY + (line++) * lineHeight, 2.5f, glm::vec3(1.0f, 0.5f, 0.5f));
    
    line += 2;  // Linhas em branco
    
    // Instrução para voltar
    textRenderer.renderTextCentered("PRESSIONE ESC PARA VOLTAR", realHeight - 50.0f, 2.0f, glm::vec3(0.5f, 1.0f, 0.5f));
}
