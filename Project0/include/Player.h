// Guard de inclusão para evitar múltiplas definições
#ifndef PLAYER_H
#define PLAYER_H

// Biblioteca de matemática vetorial 3D
#include <glm/glm.hpp>
// Contêiner dinâmico para vetores
#include <vector>
// Estruturas e tipos do jogo (Platform, etc)
#include "GameLogic.h"

// Declaração forward da janela GLFW
struct GLFWwindow;

/**
 * @class Player
 * @brief Representa o jogador/macaco no jogo Platformer 3D.
 *
 * Esta classe gere toda a física, lógica, input e estado do jogador:
 *  - Movimento horizontal e vertical
 *  - Saltos e duplo salto
 *  - Colisões com plataformas
 *  - Inventário de bananas
 *  - Rotações e animações
 */
class Player {
public:
    /**
     * @brief Construtor: inicializa posição, velocidade, tamanho e estado do jogador.
     */
    Player();

    /**
     * @brief Atualiza o estado geral do jogador a cada frame (movimento, física, colisões).
     * @param deltaTime Tempo desde o último frame.
     * @param gravity Valor da gravidade a aplicar.
     * @param currentLevel Nível atual do jogo.
     */
    void update(float deltaTime, float gravity, int currentLevel);

    /**
     * @brief Processa input do teclado para movimento horizontal (W/A/S/D ou setas).
     * @param window Ponteiro para a janela GLFW.
     * @param deltaTime Tempo desde o último frame.
     * @param firstPersonMode True se está em modo primeira pessoa.
     * @param cameraYaw Ângulo da câmara (para direção do movimento).
     * @param currentLevel Nível atual do jogo.
     */
    void processMovement(GLFWwindow* window, float deltaTime, bool firstPersonMode, float cameraYaw, int currentLevel);

    /**
     * @brief Aplica física vertical (gravidade, queda) e verifica colisões com plataformas.
     * @param deltaTime Tempo desde o último frame.
     * @param gravity Valor da gravidade.
     * @param platforms Vetor de plataformas do nível.
     * @param platformIndex Índice da plataforma onde o jogador está (output).
     */
    void processVerticalPhysics(float deltaTime, float gravity, const std::vector<Platform>& platforms, int& platformIndex);

    /**
     * @brief Verifica se tecla de salto (espaço) foi pressionada e executa salto/duplo salto.
     * @param window Ponteiro para a janela GLFW.
     * @param spacePrev Referência ao estado anterior da tecla espaço.
     */
    void handleJump(GLFWwindow* window, bool& spacePrev);

    /**
     * @brief Verifica se o jogador colidiu com alguma banana para coletar.
     * @param bananaPos Vetor de posições das bananas.
     * @param collected Vetor de flags de bananas já recolhidas.
     */
    void checkBananaCollection(const std::vector<glm::vec3>& bananaPos, std::vector<bool>& collected);

    /**
     * @brief Testa colisão AABB entre jogador e uma plataforma específica.
     * @param platform Plataforma a testar colisão.
     * @param deltaTime Tempo desde o último frame.
     * @return True se houve colisão.
     */
    bool checkPlatformCollision(const Platform& platform, float deltaTime);

    /**
     * @brief Retorna a posição 3D atual do jogador.
     * @return Vetor posição (x, y, z).
     */
    glm::vec3 getPosition() const { return position; }

    /**
     * @brief Retorna a velocidade 3D atual (vx, vy, vz).
     * @return Vetor velocidade.
     */
    glm::vec3 getVelocity() const { return velocity; }

    /**
     * @brief Retorna o tamanho da caixa de colisão (hitbox).
     * @return Vetor tamanho (largura, altura, profundidade).
     */
    glm::vec3 getSize() const { return size; }

    /**
     * @brief Retorna a rotação atual em graus (interpolada).
     * @return Ângulo de rotação.
     */
    float getRotation() const { return rotation; }

    /**
     * @brief Retorna a rotação alvo em graus (para onde está a girar).
     * @return Ângulo alvo.
     */
    float getTargetRotation() const { return targetRotation; }

    /**
     * @brief Retorna true se o jogador está em contacto com o chão/plataforma.
     * @return True se está no chão.
     */
    bool isOnGround() const { return onGround; }

    /**
     * @brief Retorna o número de bananas no inventário.
     * @return Número de bananas.
     */
    int getBananaInventory() const { return bananaInventory; }

    /**
     * @brief Retorna true se já usou duplo salto e ainda não tocou o chão.
     * @return True se duplo salto já foi usado.
     */
    bool getHasUsedDoubleJump() const { return hasUsedDoubleJump; }

    /**
     * @brief Define nova posição do jogador.
     * @param pos Nova posição (x, y, z).
     */
    void setPosition(const glm::vec3& pos) { position = pos; }

    /**
     * @brief Define nova velocidade.
     * @param vel Novo vetor velocidade.
     */
    void setVelocity(const glm::vec3& vel) { velocity = vel; }

    /**
     * @brief Define nova rotação.
     * @param rot Novo ângulo de rotação.
     */
    void setRotation(float rot) { rotation = rot; }

    /**
     * @brief Define se está em contacto com o chão.
     * @param grounded True se está no chão.
     */
    void setOnGround(bool grounded) { onGround = grounded; }

    /**
     * @brief Adiciona uma banana ao inventário.
     */
    void addBanana() { bananaInventory++; }

    /**
     * @brief Executa salto simples (se estiver no chão).
     */
    void jump();

    /**
     * @brief Executa duplo salto consumindo uma banana do inventário.
     */
    void doubleJump();

    /**
     * @brief Reinicia jogador para posição inicial com valores padrão.
     * @param startPos Nova posição inicial.
     */
    void reset(const glm::vec3& startPos);

private:
    /**
     * @brief Posição atual no espaço 3D (x, y, z).
     */
    glm::vec3 position;

    /**
     * @brief Velocidade atual (metros por segundo).
     */
    glm::vec3 velocity;

    /**
     * @brief Dimensões da caixa de colisão.
     */
    glm::vec3 size;

    /**
     * @brief Rotação atual em graus (interpolada suavemente).
     */
    float rotation;

    /**
     * @brief Rotação alvo em graus (baseada na direção do movimento).
     */
    float targetRotation;

    /**
     * @brief Velocidade máxima de movimento horizontal.
     */
    float speed;

    /**
     * @brief Velocidade inicial vertical ao saltar.
     */
    float jumpSpeed;

    /**
     * @brief Flag: true se está apoiado numa plataforma.
     */
    bool onGround;

    /**
     * @brief Contador de bananas recolhidas (usadas para duplo salto).
     */
    int bananaInventory;

    /**
     * @brief Flag: true se usou duplo salto e ainda não aterrou.
     */
    bool hasUsedDoubleJump;
};

#endif
