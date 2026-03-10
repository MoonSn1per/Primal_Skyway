// Guard de inclusão para evitar múltiplas definições
#ifndef SHADOWRENDERER_H
#define SHADOWRENDERER_H

// Biblioteca OpenGL (funções modernas)
#include <GL/glew.h>
// Biblioteca de matemática vetorial 3D
#include <glm/glm.hpp>
// Transformações matriciais (lookAt, ortho, etc)
#include <glm/gtc/matrix_transform.hpp>
// Contêiner dinâmico para vetores
#include <vector>
// Classe de gestão de shaders
#include "Shader.h"
// Classe do jogador
#include "Player.h"
// Estruturas do jogo (Platform, ModelMesh)
#include "GameLogic.h"

/**
 * @class ShadowRenderer
 * @brief Responsável por renderizar mapas de sombras (shadow maps) usando shadow mapping.
 *
 * Esta classe gere:
 *  - Criação e configuração do framebuffer e textura de profundidade
 *  - Renderização do depth map do ponto de vista da luz
 *  - Cálculo da matriz de transformação para espaço da luz
 *  - Ligação do depth map para leitura no shader principal
 *  - Gestão de recursos OpenGL associados às sombras
 */
class ShadowRenderer {
public:
    /**
     * @brief Construtor: inicializa ponteiros e dimensões.
     */
    ShadowRenderer();

    /**
     * @brief Destrutor: liberta recursos OpenGL (FBO, textura de profundidade).
     */
    ~ShadowRenderer();

    /**
     * @brief Inicializa framebuffer de sombras e textura de profundidade.
     * @param width Largura do shadow map.
     * @param height Altura do shadow map.
     */
    void initialize(unsigned int width, unsigned int height);

    /**
     * @brief Renderiza depth map da cena do ponto de vista da luz.
     *
     * Renderiza todos os objetos que projetam sombra (jogador + plataformas).
     * @param player Referência ao jogador.
     * @param platforms Vetor de plataformas do nível.
     * @param playerModel Ponteiro para o modelo 3D do jogador.
     * @param cubeVAO VAO do cubo (fallback).
     * @param currentSkinIndex Índice da skin selecionada.
     * @param lightSpaceMatrix Matriz de transformação para espaço da luz.
     */
    void renderShadowMap(const Player& player, const std::vector<Platform>& platforms,
                        ModelMesh* playerModel, unsigned int cubeVAO, int currentSkinIndex,
                        const glm::mat4& lightSpaceMatrix);

    /**
     * @brief Calcula matriz de transformação do espaço da luz (light space matrix).
     *
     * Usada tanto no shadow pass como no render pass principal.
     * @param lightPos Posição da luz.
     * @param playerPos Posição do jogador.
     * @return Matriz 4x4 de transformação para espaço da luz.
     */
    glm::mat4 calculateLightSpaceMatrix(const glm::vec3& lightPos, const glm::vec3& playerPos) const;

    /**
     * @brief Faz bind da textura de profundidade para leitura no shader de cena.
     * @param textureUnit Unidade de textura a usar (por defeito 1).
     */
    void bindDepthMapForReading(unsigned int textureUnit = 1);

    // ===================== Getters =====================

    /**
     * @brief Retorna ID da textura de profundidade OpenGL.
     * @return ID da textura.
     */
    unsigned int getDepthMapTexture() const { return depthMap; }

    /**
     * @brief Retorna largura do shadow map em pixels.
     * @return Largura em pixels.
     */
    unsigned int getShadowWidth() const { return shadowWidth; }

    /**
     * @brief Retorna altura do shadow map em pixels.
     * @return Altura em pixels.
     */
    unsigned int getShadowHeight() const { return shadowHeight; }

    /**
     * @brief Define o shader a ser usado para shadow pass.
     * @param shader Ponteiro para o shader de sombras.
     */
    void setShader(Shader* shader);

private:
    /**
     * @brief Ponteiro para shader de profundidade (shadow_vertex/fragment.glsl).
     */
    Shader* shadowShader;

    /**
     * @brief Framebuffer Object para render-to-texture.
     */
    unsigned int depthMapFBO;

    /**
     * @brief Textura de profundidade 2D (shadow map).
     */
    unsigned int depthMap;

    /**
     * @brief Resolução horizontal do shadow map.
     */
    unsigned int shadowWidth;

    /**
     * @brief Resolução vertical do shadow map.
     */
    unsigned int shadowHeight;

    /**
     * @brief Localização do uniform "model" no shader de sombras.
     */
    unsigned int modelLoc;

    /**
     * @brief Localização do uniform "lightSpaceMatrix" no shader de sombras.
     */
    unsigned int lightSpaceLoc;

    /**
     * @brief Obtém e guarda localizações dos uniforms do shader.
     */
    void setupUniforms();
};

#endif // SHADOWRENDERER_H
