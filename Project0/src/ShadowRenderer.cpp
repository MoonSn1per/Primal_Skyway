/*
 * ShadowRenderer.cpp
 * 
 * Sistema de renderização de sombras usando shadow mapping:
 * - Cria depth map (mapa de profundidade) do ponto de vista da luz
 * - Usa framebuffer offscreen para guardar profundidades
 * - Permite criar sombras dinâmicas em tempo real
 * - Implementa projeção ortográfica para sombras tipo directional light
 */

#include "../include/ShadowRenderer.h"
#include <glm/gtc/type_ptr.hpp>
#include <iostream>

// Construtor: inicializa variáveis com valores padrão
ShadowRenderer::ShadowRenderer()
    : shadowShader(nullptr),       // Shader para renderizar sombras
      depthMapFBO(0),              // Framebuffer Object para depth map
      depthMap(0),                 // Textura que guarda profundidades
      shadowWidth(1024),           // Resolução do shadow map (largura)
      shadowHeight(1024),          // Resolução do shadow map (altura)
      modelLoc(0),                 // Localização do uniform "model"
      lightSpaceLoc(0) {           // Localização do uniform "lightSpaceMatrix"
}

// Destrutor: liberta recursos OpenGL (framebuffer e textura)
ShadowRenderer::~ShadowRenderer() {
    // Apaga framebuffer usado para depth map
    if (depthMapFBO != 0) {
        glDeleteFramebuffers(1, &depthMapFBO);
    }
    // Apaga textura do depth map
    if (depthMap != 0) {
        glDeleteTextures(1, &depthMap);
    }
}

// Inicializa sistema de sombras: cria depth map e framebuffer
void ShadowRenderer::initialize(unsigned int width, unsigned int height) {
    // Define resolução do shadow map
    // Maior resolução = sombras mais nítidas mas mais pesado
    shadowWidth = width;
    shadowHeight = height;
    
    // Cria textura para guardar profundidades (depth map)
    glGenTextures(1, &depthMap);
    glBindTexture(GL_TEXTURE_2D, depthMap);
    
    // Cria textura apenas com canal de profundidade (sem cor)
    // GL_DEPTH_COMPONENT: formato para guardar apenas profundidade
    // GL_FLOAT: cada pixel é um float (precisão de 32 bits)
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, shadowWidth, shadowHeight, 
                 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    
    // Configura filtros de textura
    // GL_NEAREST: sem suavização (sombras mais nítidas mas com aliasing)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    
    // Configura modo de repetição
    // GL_CLAMP_TO_BORDER: fora dos limites usa cor da borda
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    
    // Define cor da borda como branco (profundidade máxima = sem sombra)
    float borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
    
    // Cria framebuffer para renderizar profundidades
    glGenFramebuffers(1, &depthMapFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
    
    // Associa textura de profundidade ao framebuffer
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMap, 0);
    
    // Não precisamos de buffers de cor (só profundidade)
    glDrawBuffer(GL_NONE);  // Não escreve cores
    glReadBuffer(GL_NONE);  // Não lê cores
    
   
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);  // Volta ao framebuffer principal
}

// Define qual shader usar para renderizar sombras
void ShadowRenderer::setShader(Shader* shader) {
    shadowShader = shader;
    setupUniforms();  // Obtém localizações dos uniforms
}

// Obtém localizações dos uniforms no shader de sombras
void ShadowRenderer::setupUniforms() {
    if (!shadowShader) return;
    
    // Localização do uniform "model" (matriz de transformação do objeto)
    modelLoc = glGetUniformLocation(shadowShader->ID, "model");
    
    // Localização do uniform "lightSpaceMatrix" (transformação para espaço da luz)
    lightSpaceLoc = glGetUniformLocation(shadowShader->ID, "lightSpaceMatrix");
}

// Calcula matriz que transforma coordenadas do mundo para espaço da luz
// Esta matriz é usada para determinar se um ponto está em sombra
glm::mat4 ShadowRenderer::calculateLightSpaceMatrix(const glm::vec3& lightPos, const glm::vec3& playerPos) const {
    // Projeção ortográfica (luz direcional, raios paralelos)
    // Parâmetros: left, right, bottom, top, near, far
    // Área de 80x80 unidades centrada na luz
    glm::mat4 lightProj = glm::ortho(-40.0f, 40.0f, -40.0f, 40.0f, 1.0f, 100.0f);
    
    // Matriz de vista da luz: luz olha para a posição do jogador
    // Parâmetros: posição da luz, alvo, vetor up
    glm::mat4 lightView = glm::lookAt(
        lightPos,                      // Posição da fonte de luz
        playerPos,                     // Olha para o jogador
        glm::vec3(0.0f, 1.0f, 0.0f)   // Vetor "up" (eixo Y positivo)
    );
    
    // Combina projeção e vista (ordem: projeção * vista)
    return lightProj * lightView;
}

// Renderiza mapa de sombras: desenha cena do ponto de vista da luz
// Guarda profundidades na textura depthMap para usar depois na renderização normal
void ShadowRenderer::renderShadowMap(const Player& player, const std::vector<Platform>& platforms,
                                    ModelMesh* playerModel, unsigned int cubeVAO, int currentSkinIndex,
                                    const glm::mat4& lightSpaceMatrix) {
    if (!shadowShader) return;  // Verifica se tem shader configurado
    
    // Muda viewport para resolução do shadow map
    glViewport(0, 0, shadowWidth, shadowHeight);
    
    // Ativa framebuffer do depth map (renderiza para textura, não para ecrã)
    glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
    
    // Limpa buffer de profundidade anterior
    glClear(GL_DEPTH_BUFFER_BIT);
    
    // Ativa shader de sombras
    shadowShader->use();
    
    // Envia matriz de transformação para espaço da luz
    glUniformMatrix4fv(lightSpaceLoc, 1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));
    
    // ========================================================================
    // RENDERIZA SOMBRA DO JOGADOR
    // ========================================================================
    
    if (playerModel && playerModel->VAO != 0) {
        // Usa modelo 3D do jogador
        
        // Calcula centro do modelo
        glm::vec3 center = (playerModel->bboxMin + playerModel->bboxMax) * 0.5f;
        
        // Calcula fator de escala para ajustar tamanho do modelo
        float modelHeight = playerModel->bboxMax.y - playerModel->bboxMin.y;
        float targetHeight = player.getSize().y;  // Altura desejada
        float scaleFactor = 0.01f;  // Escala padrão
        if (modelHeight > 1e-6f) scaleFactor = targetHeight / modelHeight;
        
        // Constrói matriz de transformação do modelo
        glm::mat4 model = glm::translate(glm::mat4(1.0f), player.getPosition());  // Posição  // Posição
        model = glm::rotate(model, glm::radians(player.getRotation()), glm::vec3(0, 1, 0));  // Rotação
        model = glm::scale(model, glm::vec3(scaleFactor));  // Escala
        model = glm::translate(model, -center);  // Centraliza modelo na origem
        
        // Ajusta rotação dependendo da skin escolhida
        // Cada modelo tem orientação diferente no ficheiro .obj
        if (currentSkinIndex == 1) {
            model = glm::rotate(model, glm::radians(0.0f), glm::vec3(0, 1, 0));    // Sem rotação extra
        } else if (currentSkinIndex == 2) {
            model = glm::rotate(model, glm::radians(180.0f), glm::vec3(0, 1, 0)); // Roda 180°
        } else {
            model = glm::rotate(model, glm::radians(180.0f), glm::vec3(0, 1, 0)); // Roda 180°
        }
        
        // Envia matriz de transformação para o shader
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
        
        // Desenha modelo do jogador
        glBindVertexArray(playerModel->VAO);
        glDrawArrays(GL_TRIANGLES, 0, playerModel->vertexCount);
    } else {
        // Fallback: usa cubo simples se modelo não estiver disponível
        
        glm::mat4 model = glm::translate(glm::mat4(1.0f), player.getPosition());  // Posição
        model = glm::rotate(model, glm::radians(player.getRotation()), glm::vec3(0, 1, 0));  // Rotação  // Rotação
        
        // Ajusta rotação dependendo da skin
        if (currentSkinIndex == 1) {
            model = glm::rotate(model, glm::radians(0.0f), glm::vec3(0, 1, 0));
        } else if (currentSkinIndex == 2) {
            model = glm::rotate(model, glm::radians(180.0f), glm::vec3(0, 1, 0));
        } else {
            model = glm::rotate(model, glm::radians(180.0f), glm::vec3(0, 1, 0));
        }
        
        model = glm::scale(model, player.getSize());  // Escala para tamanho do jogador
        
        // Envia matriz para o shader
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
        
        // Desenha cubo simples (36 vértices = 12 triângulos = 6 faces)
        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
    }
    
    // ========================================================================
    // RENDERIZA SOMBRAS DAS PLATAFORMAS
    // ========================================================================
    
    for (const auto &plat : platforms) {
        // Ignora plataformas invisíveis (intermitentes)
        if (plat.isBlinking && !plat.isVisible) continue;
        
        // Matriz de transformação da plataforma
        glm::mat4 m = glm::translate(glm::mat4(1.0f), plat.pos);  // Posição
        m = glm::scale(m, plat.size);  // Tamanho (largura, altura, profundidade)
        
        // Envia matriz para o shader
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(m));
        
        // Desenha plataforma como cubo
        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
    }
    
    // Volta ao framebuffer principal (ecrã)
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

// Ativa textura do depth map para leitura no shader principal
// Esta textura contém as profundidades vistas da luz
// O shader principal usa isto para determinar se um pixel está em sombra
void ShadowRenderer::bindDepthMapForReading(unsigned int textureUnit) {
    // Ativa unidade de textura especificada (normalmente 1)
    glActiveTexture(GL_TEXTURE0 + textureUnit);
    
    // Associa textura do depth map a esta unidade
    glBindTexture(GL_TEXTURE_2D, depthMap);
}
