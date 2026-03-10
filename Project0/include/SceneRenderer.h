// Guard de inclusão para evitar múltiplas definições
#ifndef SCENERENDERER_H
#define SCENERENDERER_H

// Biblioteca OpenGL (funções modernas)
#include <GL/glew.h>
// Biblioteca de matemática vetorial 3D
#include <glm/glm.hpp>
// Transformações matriciais (rotate, translate, scale)
#include <glm/gtc/matrix_transform.hpp>
// Contêiner dinâmico para vetores
#include <vector>
// Estruturas e tipos do jogo (Platform, ModelMesh, etc)
#include "GameLogic.h"
// Classe de gestão de shaders
#include "Shader.h"
// Classe do jogador
#include "Player.h"
// Classe da câmara
#include "Camera.h"

/**
 * @class SceneRenderer
 * @brief Responsável por renderizar toda a cena 3D do jogo Platformer.
 *
 * Esta classe gere:
 *  - Renderização de plataformas, ambiente, objetos colecionáveis e jogador
 *  - Carregamento e gestão de texturas
 *  - Configuração de shaders e uniforms
 *  - Otimização de recursos gráficos
 */
class SceneRenderer {
public:
    /**
     * @brief Construtor: inicializa ponteiros e IDs.
     */
    SceneRenderer();

    /**
     * @brief Destrutor: liberta recursos OpenGL (VAOs, texturas).
     */
    ~SceneRenderer();

    /**
     * @brief Inicializa shaders, carrega texturas e configura uniforms.
     * @param cubeVAO VAO do cubo genérico usado para plataformas.
     */
    void initialize(unsigned int cubeVAO);

    // ===================== Funções de renderização principais =====================

    /**
     * @brief Renderiza o skybox (cubo que segue o jogador).
     * @param camera Referência à câmara do jogo.
     * @param player Referência ao jogador.
     * @param view Matriz de visão.
     * @param proj Matriz de projeção.
     */
    void renderSkybox(const Camera& camera, const Player& player, const glm::mat4& view, const glm::mat4& proj);

    /**
     * @brief Renderiza as 4 paredes de selva ao redor do nível.
     * @param camera Referência à câmara do jogo.
     * @param player Referência ao jogador.
     * @param view Matriz de visão.
     * @param proj Matriz de projeção.
     */
    void renderEnvironment(const Camera& camera, const Player& player, const glm::mat4& view, const glm::mat4& proj);

    /**
     * @brief Renderiza todas as plataformas do nível (com texturas, cores, efeitos).
     * @param platforms Vetor de plataformas do nível.
     * @param view Matriz de visão.
     * @param proj Matriz de projeção.
     * @param time Tempo atual do jogo (para animações).
     * @param levelCompleted True se o nível foi concluído.
     */
    void renderPlatforms(const std::vector<Platform>& platforms, const glm::mat4& view, const glm::mat4& proj, 
                        float time, bool levelCompleted);

    /**
     * @brief Renderiza as bananas ainda não coletadas (com rotação e hover).
     * @param positions Vetor de posições das bananas.
     * @param collected Vetor de flags de bananas já recolhidas.
     * @param view Matriz de visão.
     * @param proj Matriz de projeção.
     * @param time Tempo atual do jogo (para animações).
     */
    void renderBananas(const std::vector<glm::vec3>& positions, const std::vector<bool>& collected, 
                      const glm::mat4& view, const glm::mat4& proj, float time);

    /**
     * @brief Renderiza palmeiras decorativas em cima de algumas plataformas.
     * @param platforms Vetor de plataformas do nível.
     * @param view Matriz de visão.
     * @param proj Matriz de projeção.
     */
    void renderPalmTrees(const std::vector<Platform>& platforms, const glm::mat4& view, const glm::mat4& proj);

    /**
     * @brief Renderiza o jogador (modelo 3D com escala, rotação, textura/cor).
     * @param player Referência ao jogador.
     * @param currentModel Ponteiro para o modelo 3D atual.
     * @param view Matriz de visão.
     * @param proj Matriz de projeção.
     * @param currentSkinIndex Índice da skin selecionada.
     * @param currentLevel Nível atual do jogo.
     * @param levelCompleted True se o nível foi concluído.
     * @param gameFinished True se o jogo foi concluído.
     * @param firstPersonMode True se está em modo primeira pessoa.
     */
    void renderPlayer(const Player& player, ModelMesh* currentModel, const glm::mat4& view, const glm::mat4& proj,
                     int currentSkinIndex, int currentLevel, bool levelCompleted, bool gameFinished, bool firstPersonMode);

    /**
     * @brief Renderiza o chão do oceano (plano azul abaixo de tudo).
     * @param player Referência ao jogador.
     * @param view Matriz de visão.
     * @param proj Matriz de projeção.
     */
    void renderOceanFloor(const Player& player, const glm::mat4& view, const glm::mat4& proj);

    // ===================== Setters de configuração =====================

    /**
     * @brief Define o shader a ser usado para renderização.
     * @param shader Ponteiro para o shader de cena.
     */
    void setShader(Shader* shader);

    /**
     * @brief Define uniforms de iluminação (posição, cor, viewPos, shadowMap).
     * @param lightPos Posição da luz.
     * @param lightColor Cor da luz.
     * @param viewPos Posição da câmara.
     * @param lightSpace Matriz de espaço de luz (para sombras).
     */
    void setLightingUniforms(const glm::vec3& lightPos, const glm::vec3& lightColor, const glm::vec3& viewPos, const glm::mat4& lightSpace);

private:
    /**
     * @brief Ponteiro para o shader de cena 3D.
     */
    Shader* sceneShader;

    /**
     * @brief VAO do cubo usado para plataformas.
     */
    unsigned int platformVAO;

    // ===================== IDs de texturas carregadas =====================

    /**
     * @brief Textura do céu/skybox.
     */
    unsigned int skyTexture;
    /**
     * @brief Textura das paredes de selva.
     */
    unsigned int jungleTexture;
    /**
     * @brief Textura da água.
     */
    unsigned int waterTexture;
    /**
     * @brief Textura do chão (pedra/terra).
     */
    unsigned int groundTexture;

    // ===================== Flags de texturas =====================

    /**
     * @brief True se a textura do céu foi carregada.
     */
    bool hasSkyTex;
    /**
     * @brief True se a textura da selva foi carregada.
     */
    bool hasJungleTex;
    /**
     * @brief True se a textura da água foi carregada.
     */
    bool hasWaterTex;
    /**
     * @brief True se a textura do chão foi carregada.
     */
    bool hasGroundTex;

    // ===================== Localizações de uniforms =====================

    /**
     * @brief Localização do uniform Model.
     */
    unsigned int mLoc;
    /**
     * @brief Localização do uniform View.
     */
    unsigned int vLoc;
    /**
     * @brief Localização do uniform Projection.
     */
    unsigned int pLoc;
    /**
     * @brief Localização do uniform Color.
     */
    unsigned int cLoc;
    /**
     * @brief Localização do uniform UseTexture.
     */
    unsigned int useTexLoc;
    /**
     * @brief Localização do uniform Texture.
     */
    unsigned int texLoc;
    /**
     * @brief Localização do uniform NoLighting.
     */
    unsigned int noLightingLoc;

    /**
     * @brief Carrega todas as texturas do disco usando lodepng.
     */
    void loadTextures();

    /**
     * @brief Obtém e guarda localizações de todos os uniforms do shader.
     */
    void setupUniforms();
};

#endif // SCENERENDERER_H
