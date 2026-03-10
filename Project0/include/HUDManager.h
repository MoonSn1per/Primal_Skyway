// Guard de inclusão para evitar múltiplas definições
#ifndef HUDMANAGER_H
#define HUDMANAGER_H

// Biblioteca OpenGL (funções modernas)
#include <GL/glew.h>
// Biblioteca de matemática vetorial 3D
#include <glm/glm.hpp>
// Biblioteca para strings C++
#include <string>
// Classe de gestão de shaders
#include "Shader.h"
// Classe de renderização de texto
#include "TextRenderer.h"

/**
 * @brief Classe responsável por renderizar o HUD/UI 2D do jogo
 *
 * Gere a apresentação de ícones, temporizador, mensagens temporárias,
 * informação de nível e outros elementos gráficos sobrepostos ao jogo.
 */
class HUDManager {
public:
    /**
     * @brief Construtor: inicializa ponteiros e dimensões
     */
    HUDManager();

    /**
     * @brief Destrutor: liberta recursos OpenGL (VAO, VBO)
     */
    ~HUDManager();

    /**
     * @brief Inicializa shaders, cria quad 2D e configura uniforms
     * @param screenWidth Largura do ecrã em pixels
     * @param screenHeight Altura do ecrã em pixels
     */
    void initialize(int screenWidth, int screenHeight);

    /**
     * @brief Renderiza ícones de bananas no canto superior esquerdo
     * @param count Número de bananas a mostrar
     * @param bananaTexture ID da textura da banana
     * @param hasTexture True se a textura está carregada
     */
    void renderBananaIcons(int count, unsigned int bananaTexture, bool hasTexture);

    /**
     * @brief Renderiza temporizador no canto superior direito (formato MM:SS.ss)
     * @param elapsedTime Tempo decorrido em segundos
     */
    void renderTimer(float elapsedTime);

    /**
     * @brief Renderiza mensagem temporária no centro do ecrã (com fade out)
     * @param message Texto da mensagem
     * @param messageAge Tempo desde que a mensagem apareceu
     * @param messageDuration Duração total da mensagem
     */
    void renderMessage(const std::string& message, float messageAge, float messageDuration);

    /**
     * @brief Renderiza informação do nível no canto inferior (ex: "Level 2/5")
     * @param currentLevel Nível atual
     * @param maxLevels Número total de níveis
     * @param levelCompleted True se o nível foi concluído
     * @param gameFinished True se o jogo terminou
     */
    void renderLevelInfo(int currentLevel, int maxLevels, bool levelCompleted, bool gameFinished);

    /**
     * @brief Atualiza dimensões do ecrã quando janela é redimensionada
     * @param width Nova largura
     * @param height Nova altura
     */
    void updateScreenSize(int width, int height);

    /**
     * @brief Define o shader a ser usado para renderização HUD
     * @param shader Ponteiro para o shader
     */
    void setShader(Shader* shader);

    /**
     * @brief Define o renderizador de texto a usar
     * @param renderer Ponteiro para o renderizador de texto
     */
    void setTextRenderer(TextRenderer* renderer);
    
private:
    /** @brief Ponteiro para shader de UI 2D */
    Shader* hudShader;
    /** @brief Ponteiro para renderizador de texto bitmap */
    TextRenderer* textRenderer;

    /** @brief Dimensões atuais do ecrã em pixels */
    int screenWidth;
    int screenHeight;

    /** @brief VAO do quad 2D usado para ícones */
    unsigned int hudVAO;
    /** @brief VBO do quad 2D */
    unsigned int hudVBO;

    /** @brief Localizações dos uniforms no shader (cached para performance) */
    unsigned int modelLoc;     ///< Matriz Model (posição/escala do quad)
    unsigned int viewLoc;      ///< Matriz View (sempre identidade para HUD)
    unsigned int projLoc;      ///< Matriz Projection (ortográfica)
    unsigned int useTexLoc;    ///< Flag: usar textura ou cor sólida
    unsigned int texLoc;       ///< Sampler da textura
    unsigned int colorLoc;     ///< Cor sólida (se não usar textura)

    /**
     * @brief Cria geometria do quad 2D (2 triângulos com UVs)
     */
    void setupQuad();

    /**
     * @brief Obtém e guarda localizações de todos os uniforms do shader
     */
    void setupUniforms();
};

#endif // HUDMANAGER_H
