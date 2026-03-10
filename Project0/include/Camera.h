// Guard de inclusão para evitar múltiplas definições
#ifndef CAMERA_H
#define CAMERA_H

// Biblioteca de matemática vetorial e matricial 3D
#include <glm/glm.hpp>
// Transformações matriciais (lookAt, perspective, etc)
#include <glm/gtc/matrix_transform.hpp>

// Declaração forward da estrutura do modelo 3D
struct ModelMesh;

/**
 * @brief Classe que gere a câmara do jogo
 *
 * Suporta múltiplos modos de visualização:
 * - Primeira pessoa (câmara na cabeça do jogador)
 * - Terceira pessoa (câmara atrás e acima do jogador)
 * - Vista lateral 2D (nível especial)
 */
class Camera {
public:
    /**
     * @brief Construtor da câmara
     * @param position Posição inicial da câmara
     * @param yaw Ângulo horizontal inicial (graus)
     * @param pitch Ângulo vertical inicial (graus)
     */
    Camera(glm::vec3 position = glm::vec3(0.0f, 5.0f, 10.0f), float yaw = -90.0f, float pitch = 0.0f);

    /**
     * @brief Retorna a matriz View (lookAt) para o shader
     * @return Matriz 4x4 de visualização
     */
    glm::mat4 getViewMatrix() const;

    /**
     * @brief Retorna a matriz Projection (perspetiva) com ratio de aspecto
     * @param aspectRatio Razão largura/altura da viewport
     * @return Matriz 4x4 de projeção
     */
    glm::mat4 getProjectionMatrix(float aspectRatio) const;

    /**
     * @brief Calcula posição e orientação da câmara de acordo com modo de jogo
     * @param playerPos Posição do jogador
     * @param playerSize Tamanho do jogador
     * @param sideViewCamera True se vista lateral 2D
     * @param firstPersonMode True se primeira pessoa
     * @param currentSkinIndex Índice do modelo atual
     * @param currentModel Modelo 3D atual (para bbox)
     */
    void calculateViewForGame(
        const glm::vec3& playerPos,
        const glm::vec3& playerSize,
        bool sideViewCamera,
        bool firstPersonMode,
        int currentSkinIndex,
        ModelMesh* currentModel
    );

    /**
     * @brief Processa movimento do rato para rodar câmara (primeira pessoa)
     * @param xoffset Movimento horizontal do rato
     * @param yoffset Movimento vertical do rato
     * @param constrainPitch Limita pitch para evitar inversão
     */
    void processMouseMovement(float xoffset, float yoffset, bool constrainPitch = true);

    /**
     * @brief Atualiza posição da câmara suavemente em direção ao alvo
     * @param targetPos Posição do alvo
     * @param firstPerson True se primeira pessoa
     * @param sideView True se vista lateral
     */
    void updatePosition(const glm::vec3& targetPos, bool firstPerson, bool sideView);

    /** @brief Retorna posição 3D atual da câmara */
    glm::vec3 getPosition() const { return position; }
    /** @brief Retorna vetor direção frontal (para onde a câmara aponta) */
    glm::vec3 getFront() const { return front; }
    /** @brief Retorna vetor "cima" da câmara */
    glm::vec3 getUp() const { return up; }
    /** @brief Retorna ângulo yaw (rotação horizontal) em graus */
    float getYaw() const { return yaw; }
    /** @brief Retorna ângulo pitch (rotação vertical) em graus */
    float getPitch() const { return pitch; }
    /** @brief Retorna field of view (ângulo de visão) em graus */
    float getFOV() const { return fov; }

    /** @brief Define novo FOV */
    void setFOV(float newFov) { fov = newFov; }
    /** @brief Define novo yaw e atualiza vetores da câmara */
    void setYaw(float newYaw) { yaw = newYaw; updateCameraVectors(); }
    /** @brief Define novo pitch e atualiza vetores da câmara */
    void setPitch(float newPitch) { pitch = newPitch; updateCameraVectors(); }
    
private:
    /** @brief Posição atual da câmara no espaço 3D */
    glm::vec3 position;
    /** @brief Vetor direção frontal (normalizado) */
    glm::vec3 front;
    /** @brief Vetor "cima" da câmara (normalizado) */
    glm::vec3 up;
    /** @brief Vetor direção direita (normalizado) */
    glm::vec3 right;
    /** @brief Vetor "cima" do mundo (geralmente 0,1,0) */
    glm::vec3 worldUp;

    /** @brief Rotação horizontal em graus (-90 = olhar para -Z) */
    float yaw;
    /** @brief Rotação vertical em graus (limitada entre -89 e 89) */
    float pitch;
    /** @brief Campo de visão em graus (tipicamente 45-90) */
    float fov;

    /** @brief Sensibilidade do rato (multiplicador para movimento) */
    float mouseSensitivity;

    /** @brief Offset da câmara em terceira pessoa (distância ao jogador) */
    glm::vec3 offset;

    /** @brief Posição calculada da câmara (usada internamente para suavização) */
    glm::vec3 viewPos;
    /** @brief Alvo onde a câmara aponta (lookAt target) */
    glm::vec3 lookAtTarget;

    /**
     * @brief Recalcula vetores front/right/up baseados em yaw e pitch
     */
    void updateCameraVectors();
};

#endif
