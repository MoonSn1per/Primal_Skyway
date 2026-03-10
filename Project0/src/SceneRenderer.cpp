/*
 * SceneRenderer.cpp
 * 
 * Renderização de todos os elementos 3D da cena:
 * - Plataformas (fixas, móveis, intermitentes)
 * - Ambiente (skybox, água, vegetação)
 * - Objetos colecionáveis (bananas)
 * - Modelo do jogador
 */

#include "../include/SceneRenderer.h"
#include "../include/lodepng.h"
#include "../include/ResourceManager.h"
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <algorithm>

// Construtor - inicializa ponteiros e IDs a valores padrão
SceneRenderer::SceneRenderer() 
    : sceneShader(nullptr), platformVAO(0), // Shader e VAO do cubo
      skyTexture(0), jungleTexture(0), waterTexture(0), groundTexture(0), // IDs de texturas
      hasSkyTex(false), hasJungleTex(false), hasWaterTex(false), hasGroundTex(false), // Flags de disponibilidade
      mLoc(0), vLoc(0), pLoc(0), cLoc(0), useTexLoc(0), texLoc(0), noLightingLoc(0) { // Localizações de uniforms
}

// Destrutor - texturas são geridas pelo ResourceManager (Singleton)
SceneRenderer::~SceneRenderer() {
    // Textures are managed by ResourceManager
}

// Inicializa o renderizador com o VAO do cubo (usado para plataformas e quads)
void SceneRenderer::initialize(unsigned int cubeVAO) {
    platformVAO = cubeVAO; // Guarda referência ao VAO do cubo genérico
    loadTextures(); // Carrega todas as texturas de ambiente
}

// Carrega texturas de ambiente usando ResourceManager
void SceneRenderer::loadTextures() {
    ResourceManager& resMgr = ResourceManager::getInstance(); // Obtém instância do Singleton
    
    // Carrega textura do chão das plataformas
    groundTexture = resMgr.loadTexture("assets/textures/ground_game.png");
    hasGroundTex = (groundTexture != 0); // Verifica se carregou com sucesso
    
    // Carrega textura do céu (skybox)
    skyTexture = resMgr.loadTexture("assets/textures/sky.png");
    hasSkyTex = (skyTexture != 0);
    
    // Carrega textura da selva (paredes de fundo)
    jungleTexture = resMgr.loadTexture("assets/textures/background_jungle.png");
    hasJungleTex = (jungleTexture != 0);
    
    // Carrega textura da água (chão do oceano)
    waterTexture = resMgr.loadTexture("assets/textures/water_ground.png");
    hasWaterTex = (waterTexture != 0);
}

/**
 * @brief Define o shader usado para renderizar a cena 3D.
 * @param shader Ponteiro para o shader de cena.
 */
void SceneRenderer::setShader(Shader* shader) {
    sceneShader = shader; // Guarda ponteiro para o shader
    setupUniforms(); // Configura localizações dos uniforms
}

/**
 * @brief Obtém e guarda as localizações de todos os uniforms do shader.
 *
 * Esta função faz cache das localizações dos uniforms mais usados para performance.
 */
void SceneRenderer::setupUniforms() {
    if (!sceneShader) return; // Verifica se o shader está definido
    // Obtém localização de cada uniform pelo nome
    mLoc = glGetUniformLocation(sceneShader->ID, "model"); // Matriz de modelo (transformação do objeto)
    vLoc = glGetUniformLocation(sceneShader->ID, "view"); // Matriz de vista (posição da câmara)
    pLoc = glGetUniformLocation(sceneShader->ID, "projection"); // Matriz de projeção (perspetiva)
    cLoc = glGetUniformLocation(sceneShader->ID, "objectColor"); // Cor sólida do objeto
    useTexLoc = glGetUniformLocation(sceneShader->ID, "useTexture"); // Flag para usar textura
    texLoc = glGetUniformLocation(sceneShader->ID, "tex"); // Sampler de textura
    noLightingLoc = glGetUniformLocation(sceneShader->ID, "noLighting"); // Flag para desativar iluminação
}

/**
 * @brief Configura parâmetros de iluminação e sombras no shader.
 *
 * Define uniforms de posição e cor da luz, posição da câmara e matriz de espaço de luz para sombras.
 *
 * @param lightPos Posição da luz.
 * @param lightColor Cor da luz.
 * @param viewPos Posição da câmara.
 * @param lightSpace Matriz de espaço de luz (para sombras).
 */
void SceneRenderer::setLightingUniforms(const glm::vec3& lightPos, const glm::vec3& lightColor, 
                                       const glm::vec3& viewPos, const glm::mat4& lightSpace) {
    if (!sceneShader) return;
    sceneShader->use(); // Ativa o shader
    // Define posição da luz (para cálculo de iluminação difusa/especular)
    sceneShader->setVec3("lightPos", lightPos);
    // Define cor da luz (normalmente branco ou ligeiramente amarelado)
    sceneShader->setVec3("lightColor", lightColor);
    // Define posição da câmara (para cálculo de reflexões especulares)
    sceneShader->setVec3("viewPos", viewPos);
    // Define matriz de espaço da luz (para mapeamento de sombras)
    sceneShader->setMat4("lightSpaceMatrix", lightSpace);
    // Configura shadowMap para usar unidade de textura 1 (unidade 0 é para texturas normais)
    sceneShader->setInt("shadowMap", 1);
}

// Renderiza skybox que acompanha o jogador (sempre acima dele)
void SceneRenderer::renderSkybox(const Camera& camera, const Player& player, 
                                 const glm::mat4& view, const glm::mat4& proj) {
    if (!hasSkyTex || !sceneShader) return; // Verifica se textura existe
    
    glDisable(GL_DEPTH_TEST); // Desativa teste de profundidade (skybox sempre no fundo)
    sceneShader->use();
    glUniform1i(useTexLoc, 1); // Ativa modo de textura
    glUniform1i(noLightingLoc, 1); // Desativa iluminação (céu sempre brilhante)
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, skyTexture); // Ativa textura do céu
    
    // Posiciona skybox 60 unidades acima do jogador (acompanha XZ, fixo em Y)
    glm::mat4 skyModel = glm::translate(glm::mat4(1.0f), glm::vec3(player.getPosition().x, 60.0f, player.getPosition().z));
    skyModel = glm::rotate(skyModel, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f)); // Roda para ficar horizontal
    skyModel = glm::scale(skyModel, glm::vec3(250.0f, 250.0f, 1.0f)); // Escala grande (250x250m)
    
    // Envia matrizes para o shader
    glUniformMatrix4fv(mLoc, 1, GL_FALSE, glm::value_ptr(skyModel));
    glUniformMatrix4fv(vLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(pLoc, 1, GL_FALSE, glm::value_ptr(proj));
    
    glBindVertexArray(platformVAO); // Usa VAO do cubo (apenas 1 face visível)
    glDrawArrays(GL_TRIANGLES, 0, 6); // Desenha quad (6 vértices = 2 triângulos)
    
    glEnable(GL_DEPTH_TEST); // Reativa teste de profundidade
    glBindTexture(GL_TEXTURE_2D, 0);
    glUniform1i(noLightingLoc, 0); // Reativa iluminação para outros objetos
}

// Renderiza vegetação e elementos decorativos (paredes de selva que acompanham o jogador)
void SceneRenderer::renderEnvironment(const Camera& camera, const Player& player, 
                                     const glm::mat4& view, const glm::mat4& proj) {
    if (!sceneShader) return;
    
    sceneShader->use();
    glUniformMatrix4fv(vLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(pLoc, 1, GL_FALSE, glm::value_ptr(proj));
    
    // Renderiza paredes de selva nas 4 direções (criam sensação de ambiente fechado)
    if (hasJungleTex) {
        glDisable(GL_DEPTH_TEST); // Sempre no fundo
        glUniform1i(useTexLoc, 1); // Usa textura
        glUniform1i(noLightingLoc, 1); // Sem iluminação (sempre visível)
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, jungleTexture);
        
        // Dimensões das paredes
        float wallDist = 100.0f; // Distância do jogador (100m)
        float wallWidth = 200.0f; // Largura da parede
        float wallHeight = 100.0f; // Altura da parede
        
        // Parede da frente (sul)
        glm::mat4 wallModel = glm::translate(glm::mat4(1.0f), glm::vec3(player.getPosition().x, 0.0f, player.getPosition().z - wallDist));
        wallModel = glm::rotate(wallModel, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Roda para virar para o jogador
        wallModel = glm::rotate(wallModel, glm::radians(180.0f), glm::vec3(0.0f, 0.0f, 1.0f)); // Inverte verticalmente
        wallModel = glm::scale(wallModel, glm::vec3(wallWidth, wallHeight, 1.0f));
        glUniformMatrix4fv(mLoc, 1, GL_FALSE, glm::value_ptr(wallModel));
        glBindVertexArray(platformVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6); // Desenha quad
        
        // Parede de trás (norte)
        wallModel = glm::translate(glm::mat4(1.0f), glm::vec3(player.getPosition().x, 0.0f, player.getPosition().z + wallDist));
        wallModel = glm::rotate(wallModel, glm::radians(180.0f), glm::vec3(0.0f, 0.0f, 1.0f));
        wallModel = glm::scale(wallModel, glm::vec3(wallWidth, wallHeight, 1.0f));
        glUniformMatrix4fv(mLoc, 1, GL_FALSE, glm::value_ptr(wallModel));
        glDrawArrays(GL_TRIANGLES, 0, 6);
        
        // Parede da esquerda (oeste)
        wallModel = glm::translate(glm::mat4(1.0f), glm::vec3(player.getPosition().x - wallDist, 0.0f, player.getPosition().z));
        wallModel = glm::rotate(wallModel, glm::radians(-90.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Roda 90º para esquerda
        wallModel = glm::rotate(wallModel, glm::radians(180.0f), glm::vec3(0.0f, 0.0f, 1.0f));
        wallModel = glm::scale(wallModel, glm::vec3(wallWidth, wallHeight, 1.0f));
        glUniformMatrix4fv(mLoc, 1, GL_FALSE, glm::value_ptr(wallModel));
        glDrawArrays(GL_TRIANGLES, 0, 6);
        
        // Parede da direita (este)
        wallModel = glm::translate(glm::mat4(1.0f), glm::vec3(player.getPosition().x + wallDist, 0.0f, player.getPosition().z));
        wallModel = glm::rotate(wallModel, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Roda 90º para direita
        wallModel = glm::rotate(wallModel, glm::radians(180.0f), glm::vec3(0.0f, 0.0f, 1.0f));
        wallModel = glm::scale(wallModel, glm::vec3(wallWidth, wallHeight, 1.0f));
        glUniformMatrix4fv(mLoc, 1, GL_FALSE, glm::value_ptr(wallModel));
        glDrawArrays(GL_TRIANGLES, 0, 6);
        
        glEnable(GL_DEPTH_TEST); // Reativa teste de profundidade
        glBindTexture(GL_TEXTURE_2D, 0);
        glUniform1i(noLightingLoc, 0); // Reativa iluminação
    }
}

// Renderiza plano de água abaixo de tudo (oceano)
void SceneRenderer::renderOceanFloor(const Player& player, const glm::mat4& view, const glm::mat4& proj) {
    if (!hasWaterTex || !sceneShader) return; // Verifica se textura existe
    
    glDisable(GL_DEPTH_TEST); // Sempre no fundo
    sceneShader->use();
    glUniform1i(useTexLoc, 1); // Usa textura
    glUniform1i(noLightingLoc, 1); // Sem iluminação
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, waterTexture);
    
    glUniformMatrix4fv(vLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(pLoc, 1, GL_FALSE, glm::value_ptr(proj));
    
    // Plano horizontal 50 unidades abaixo do jogador (acompanha XZ)
    glm::mat4 floorModel = glm::translate(glm::mat4(1.0f), glm::vec3(player.getPosition().x, -50.0f, player.getPosition().z));
    floorModel = glm::rotate(floorModel, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f)); // Roda para ficar horizontal
    floorModel = glm::scale(floorModel, glm::vec3(300.0f, 300.0f, 1.0f)); // 300x300 metros
    
    glUniformMatrix4fv(mLoc, 1, GL_FALSE, glm::value_ptr(floorModel));
    glBindVertexArray(platformVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    
    glEnable(GL_DEPTH_TEST); // Reativa teste de profundidade
    glBindTexture(GL_TEXTURE_2D, 0);
    glUniform1i(noLightingLoc, 0); // Reativa iluminação
}

// Renderiza plataformas com suporte para texturas, animações e efeitos especiais
void SceneRenderer::renderPlatforms(const std::vector<Platform>& platforms, const glm::mat4& view, 
                                   const glm::mat4& proj, float time, bool levelCompleted) {
    if (!sceneShader) return;
    
    sceneShader->use();
    glUniformMatrix4fv(vLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(pLoc, 1, GL_FALSE, glm::value_ptr(proj));
    glBindVertexArray(platformVAO); // Usa VAO do cubo (36 vértices)
    
    float pulseTime = time * 3.0f; // Velocidade de pulsação (3x mais rápido)
    
    // Renderiza cada plataforma individualmente
    for (const auto &plat : platforms) {
        // Ignora plataformas intermitentes invisíveis
        if (plat.isBlinking && !plat.isVisible) continue;
        
        // Define textura da plataforma (prioridade: textura própria > textura padrão > cor sólida)
        if (plat.hasTexture && plat.textureID != 0) {
            // Plataforma tem textura específica (ex: pedra para plataformas intermitentes)
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, plat.textureID);
            glUniform1i(useTexLoc, 1); // Ativa modo textura
        } else if (hasGroundTex) {
            // Usa textura padrão do chão
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, groundTexture);
            glUniform1i(useTexLoc, 1);
        } else {
            // Sem texturas disponíveis, usa cor sólida
            glBindTexture(GL_TEXTURE_2D, 0);
            glUniform1i(useTexLoc, 0);
        }
        
        // Define cor com efeitos visuais (apenas se não houver textura)
        if (plat.isGoalPlatform && !levelCompleted) {
            // Plataforma final: efeito de pulsação (oscila entre 70% e 100% de brilho)
            float pulse = sin(pulseTime) * 0.3f + 0.7f;
            if (!hasGroundTex && !plat.hasTexture) {
                glUniform3f(cLoc, plat.color.r * pulse, plat.color.g * pulse, plat.color.b);
            }
        } else {
            if (!hasGroundTex && !plat.hasTexture) {
                // Plataforma intermitente: efeito de piscar antes de desaparecer
                if (plat.isBlinking && plat.blinkTimer > plat.blinkInterval * 0.7f) {
                    // Nos últimos 30% do tempo visível, pisca rapidamente
                    float blinkEffect = sin(plat.blinkTimer * 20.0f) * 0.3f + 0.7f;
                    glUniform3f(cLoc, plat.color.r * blinkEffect, plat.color.g * blinkEffect, plat.color.b * blinkEffect);
                } else {
                    // Cor normal
                    glUniform3f(cLoc, plat.color.r, plat.color.g, plat.color.b);
                }
            }
        }
        
        // Cria matriz de modelo (transformação da plataforma)
        glm::mat4 m = glm::translate(glm::mat4(1.0f), plat.pos); // Posição
        m = glm::scale(m, plat.size); // Tamanho (largura, altura, profundidade)
        glUniformMatrix4fv(mLoc, 1, GL_FALSE, glm::value_ptr(m));
        glDrawArrays(GL_TRIANGLES, 0, 36); // Desenha cubo completo (36 vértices)
    }
    
    glBindTexture(GL_TEXTURE_2D, 0); // Desativa textura
}

// Renderiza bananas com rotação e escala animada
void SceneRenderer::renderBananas(const std::vector<glm::vec3>& positions, const std::vector<bool>& collected,
                                 const glm::mat4& view, const glm::mat4& proj, float time) {
    if (positions.empty() || !sceneShader) return; // Verifica se há bananas para desenhar
    
    sceneShader->use();
    glUniformMatrix4fv(vLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(pLoc, 1, GL_FALSE, glm::value_ptr(proj));
    
    extern ModelMesh bananaModel; // Modelo 3D da banana (variável global)
    
    // Se o modelo da banana foi carregado com sucesso
    if (bananaModel.VAO != 0) {
        // Ativa textura se disponível
        if (bananaModel.hasTexture) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, bananaModel.textureID);
            glUniform1i(useTexLoc, 1);
        } else {
            glUniform1i(useTexLoc, 0); // Sem textura
        }
        
        // Desenha cada banana individualmente
        for (size_t i = 0; i < positions.size(); ++i) {
            if (collected[i]) continue; // Ignora bananas já coletadas
            
            // Cria matriz de modelo com rotação automática
            glm::mat4 bm = glm::translate(glm::mat4(1.0f), positions[i]); // Posição
            bm = glm::rotate(bm, time * 2.0f, glm::vec3(0.0f, 1.0f, 0.0f)); // Rota no eixo Y (2 rad/s)
            bm = glm::scale(bm, glm::vec3(0.10f)); // Escala pequena (10% do tamanho original)
            glUniformMatrix4fv(mLoc, 1, GL_FALSE, glm::value_ptr(bm));
            glBindVertexArray(bananaModel.VAO);
            glDrawArrays(GL_TRIANGLES, 0, bananaModel.vertexCount);
        }
        
        glBindTexture(GL_TEXTURE_2D, 0);
        glUniform1i(useTexLoc, 0);
    } else {
        // Fallback: usa cubos amarelos se o modelo não carregou
        glBindVertexArray(platformVAO);
        for (size_t i = 0; i < positions.size(); ++i) {
            if (collected[i]) continue; // Ignora bananas coletadas
            
            glUniform1i(useTexLoc, 0); // Sem textura
            glUniform3f(cLoc, 1.0f, 0.9f, 0.0f); // Cor amarelo-dourado
            glm::mat4 bm = glm::translate(glm::mat4(1.0f), positions[i]);
            bm = glm::scale(bm, glm::vec3(0.15f)); // Cubo pequeno
            glUniformMatrix4fv(mLoc, 1, GL_FALSE, glm::value_ptr(bm));
            glDrawArrays(GL_TRIANGLES, 0, 36); // Desenha cubo
        }
    }
}

// Renderiza palmeiras decorativas perto das plataformas finais
void SceneRenderer::renderPalmTrees(const std::vector<Platform>& platforms, const glm::mat4& view, const glm::mat4& proj) {
    if (!sceneShader) return;
    
    extern ModelMesh palmTreeModel; // Modelo 3D da palmeira (variável global)
    if (palmTreeModel.VAO == 0 || platforms.empty()) return; // Verifica se modelo existe
    
    sceneShader->use();
    glUniformMatrix4fv(vLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(pLoc, 1, GL_FALSE, glm::value_ptr(proj));
    
    // Procura plataforma final para colocar palmeiras
    for (const auto &plat : platforms) {
        if (!plat.isGoalPlatform) continue; // Só coloca na plataforma final
        
        // Configura textura ou cor
        if (palmTreeModel.hasTexture) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, palmTreeModel.textureID);
            glUniform1i(useTexLoc, 1);
        } else {
            glUniform1i(useTexLoc, 0);
            glUniform3f(cLoc, 0.2f, 0.6f, 0.2f); // Verde escuro (fallback)
        }
        
        // Calcula escala para palmeira ter 5m de altura
        glm::vec3 treeSize = palmTreeModel.bboxMax - palmTreeModel.bboxMin; // Tamanho do modelo
        float maxDim = std::max(treeSize.x, std::max(treeSize.y, treeSize.z)); // Maior dimensão
        float desiredHeight = 5.0f; // Altura desejada em metros
        float treeScale = desiredHeight / maxDim; // Fator de escala
        
        // Calcula espaçamento entre palmeiras (35% da largura da plataforma)
        float platformWidth = plat.size.x;
        float spacing = platformWidth * 0.35f;
        
        // Calcula centro do modelo (para centrar a rotação/escala)
        glm::vec3 centerXZ = glm::vec3(
            (palmTreeModel.bboxMin.x + palmTreeModel.bboxMax.x) * 0.5f,
            palmTreeModel.bboxMin.y, // Base no chão
            (palmTreeModel.bboxMin.z + palmTreeModel.bboxMax.z) * 0.5f
        );
        
        // Define posições das 3 palmeiras (esquerda, centro, direita)
        glm::vec3 positions[3] = {
            plat.pos + glm::vec3(-spacing + 0.3f, plat.size.y / 2.0f, -0.5f), // Esquerda
            plat.pos + glm::vec3(0.0f, plat.size.y / 2.0f, 0.8f),             // Centro (ligeiramente atrás)
            plat.pos + glm::vec3(spacing - 0.2f, plat.size.y / 2.0f, -0.3f)   // Direita
        };
        
        // Desenha as 3 palmeiras
        for (int i = 0; i < 3; i++) {
            // Cria matriz de modelo
            glm::mat4 tm = glm::translate(glm::mat4(1.0f), positions[i]); // Posição
            tm = glm::scale(tm, glm::vec3(treeScale)); // Escala uniforme
            tm = glm::translate(tm, -centerXZ); // Centra o modelo
            
            glUniformMatrix4fv(mLoc, 1, GL_FALSE, glm::value_ptr(tm));
            glBindVertexArray(palmTreeModel.VAO);
            glDrawArrays(GL_TRIANGLES, 0, palmTreeModel.vertexCount);
        }
        
        // Limpa estado
        if (palmTreeModel.hasTexture) {
            glBindTexture(GL_TEXTURE_2D, 0);
            glUniform1i(useTexLoc, 0);
        }
        break; // Só renderiza para a primeira plataforma final encontrada
    }
}

// Renderiza o modelo do jogador (gorila) com ajuste automático de escala e rotação
void SceneRenderer::renderPlayer(const Player& player, ModelMesh* currentModel, const glm::mat4& view, 
                                 const glm::mat4& proj, int currentSkinIndex, int currentLevel, 
                                 bool levelCompleted, bool gameFinished, bool firstPersonMode) {
    // Não renderiza em modo primeira pessoa ou se não houver modelo
    if (firstPersonMode || !sceneShader || !currentModel) return;
    
    sceneShader->use();
    glUniformMatrix4fv(vLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(pLoc, 1, GL_FALSE, glm::value_ptr(proj));
    
    if (currentModel->VAO != 0) {
        // Calcula centro do modelo (para centrar a rotação/escala)
        glm::vec3 center = (currentModel->bboxMin + currentModel->bboxMax) * 0.5f;
        // Calcula altura do modelo original
        float modelHeight = currentModel->bboxMax.y - currentModel->bboxMin.y;
        // Altura desejada (baseada no tamanho da hitbox do jogador)
        float targetHeight = player.getSize().y;
        // Calcula fator de escala (padrão: muito pequeno)
        float scaleFactor = 0.01f;
        if (modelHeight > 1e-6f) scaleFactor = targetHeight / modelHeight; // Escala proporcional
        
        // Ajusta posição para a posição do jogador
        glm::vec3 adjustedPos = player.getPosition();
        // Skin do baby monkey (índice 2): mais pequeno e ligeiramente mais baixo
        if (currentSkinIndex == 2) {
            scaleFactor *= 0.5f; // Metade do tamanho
            adjustedPos.y -= player.getSize().y * 0.25f; // Baixa 25% da altura
        }
        
        // Constrói matriz de modelo com todas as transformações
        glm::mat4 model = glm::translate(glm::mat4(1.0f), adjustedPos); // Posição
        model = glm::rotate(model, glm::radians(player.getRotation()), glm::vec3(0, 1, 0)); // Rotação no eixo Y
        model = glm::scale(model, glm::vec3(scaleFactor)); // Escala uniforme
        model = glm::translate(model, -center); // Centra o modelo na origem
        
        // Ajusta orientação baseado na skin
        if (currentSkinIndex == 1) {
            // Skin 1 (macaco): sem rotação adicional
            model = glm::rotate(model, glm::radians(0.0f), glm::vec3(0, 1, 0));
        } else {
            // Outras skins: vira 180º (modelo aponta para trás)
            model = glm::rotate(model, glm::radians(180.0f), glm::vec3(0, 1, 0));
        }
        
        glUniformMatrix4fv(mLoc, 1, GL_FALSE, glm::value_ptr(model));
        
        // Configura textura ou cor do jogador
        if (currentModel->hasTexture) {
            // Usa textura do modelo (skin do gorila/macaco)
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, currentModel->textureID);
            glUniform1i(useTexLoc, 1);
        } else {
            // Sem textura: usa cor baseada no estado do jogo
            glUniform1i(useTexLoc, 0);
            if (levelCompleted) {
                glUniform3f(cLoc, 1.0f, 1.0f, 0.0f); // Amarelo (vitória)
            } else if (gameFinished) {
                glUniform3f(cLoc, 1.0f, 0.0f, 1.0f); // Magenta (jogo completo)
            } else {
                // Usa cor do nível atual
                extern std::vector<LevelConfig> levelConfigs;
                glm::vec3 playerColor = levelConfigs[currentLevel - 1].levelColor;
                glUniform3f(cLoc, playerColor.r, playerColor.g, playerColor.b);
            }
        }
        
        // Desenha o modelo
        glBindVertexArray(currentModel->VAO);
        glDrawArrays(GL_TRIANGLES, 0, currentModel->vertexCount);
        
        // Limpa estado
        if (currentModel->hasTexture) {
            glBindTexture(GL_TEXTURE_2D, 0);
        }
    }
}
