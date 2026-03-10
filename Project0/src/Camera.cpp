/**
 * @file Camera.cpp
 * @brief Implementação do sistema de câmara com múltiplos modos de visualização
 * 
 * Este ficheiro implementa três modos de câmara:
 * - Terceira Pessoa: Câmara posicionada atrás e acima do jogador
 * - Primeira Pessoa: Câmara na posição da cabeça do personagem
 * - Vista Lateral 2D: Câmara fixa frontal para nível 6 (plataformas clássicas)
 */

#include "../include/Camera.h"
#include "../include/GameLogic.h"
#include <cmath>

/**
 * @brief Construtor da câmara
 * 
 * Inicializa a câmara com posição e orientação padrão.
 * 
 * @param position Posição inicial da câmara no espaço 3D
 * @param yaw Rotação horizontal inicial (padrão: -90°, olhando para -Z)
 * @param pitch Rotação vertical inicial (padrão: 0°, olhando reto)
 */
Camera::Camera(glm::vec3 position, float yaw, float pitch)
    : position(position), front(glm::vec3(0.0f, 0.0f, -1.0f)), up(glm::vec3(0.0f, 1.0f, 0.0f)),
      right(glm::vec3(1.0f, 0.0f, 0.0f)), worldUp(glm::vec3(0.0f, 1.0f, 0.0f)),
      yaw(yaw), pitch(pitch), fov(45.0f), mouseSensitivity(0.1f),
      offset(glm::vec3(2.5f, 3.0f, 7.0f)) {  // Offset terceira pessoa: trás, acima, distante
    updateCameraVectors();  // Calcular vetores direcionais iniciais
}

/**
 * @brief Obtém a matriz de visualização (View Matrix)
 * 
 * A view matrix transforma coordenadas do espaço mundial para o espaço da câmara.
 * Utiliza a função lookAt do GLM que constrói uma matriz a partir de:
 * - Posição da câmara (eye)
 * - Ponto alvo (center)
 * - Vetor "para cima" (up)
 * 
 * @return Matriz 4x4 de visualização
 */
glm::mat4 Camera::getViewMatrix() const {
    return glm::lookAt(viewPos, lookAtTarget, glm::vec3(0.0f, 1.0f, 0.0f));
}

/**
 * @brief Obtém a matriz de projeção perspetiva
 * 
 * A projection matrix transforma coordenadas do espaço da câmara para
 * coordenadas normalizadas do dispositivo (NDC - Normalized Device Coordinates).
 * 
 * Parâmetros da projeção:
 * - FOV: 45° (campo de visão vertical)
 * - Aspect Ratio: largura/altura da janela
 * - Near Plane: 0.1 (objetos mais próximos que isto não são renderizados)
 * - Far Plane: 200.0 (objetos mais distantes que isto não são renderizados)
 * 
 * @param aspectRatio Razão largura/altura da viewport
 * @return Matriz 4x4 de projeção perspetiva
 */
glm::mat4 Camera::getProjectionMatrix(float aspectRatio) const {
    return glm::perspective(glm::radians(fov), aspectRatio, 0.1f, 200.0f);
}

/**
 * @brief Processa movimento do rato para rotação da câmara (primeira pessoa)
 * 
 * Atualiza os ângulos yaw (horizontal) e pitch (vertical) baseado no
 * movimento do rato. Usado apenas no modo de primeira pessoa.
 * 
 * Limitações:
 * - Pitch limitado a [-89°, 89°] para evitar gimbal lock
 * - Sensibilidade aplicada para controlo suave
 * 
 * @param xoffset Movimento horizontal do rato (delta X)
 * @param yoffset Movimento vertical do rato (delta Y)
 * @param constrainPitch Se true, limita pitch para evitar inversão da câmara
 */
void Camera::processMouseMovement(float xoffset, float yoffset, bool constrainPitch) {
    xoffset *= mouseSensitivity;  // Aplicar sensibilidade (0.1 = 10% do movimento)
    yoffset *= mouseSensitivity;
    
    yaw += xoffset;    // Rotação horizontal (esquerda/direita)
    pitch += yoffset;  // Rotação vertical (cima/baixo)
    
    // Limitar pitch para prevenir câmara invertida
    if (constrainPitch) {
        if (pitch > 89.0f) pitch = 89.0f;    // Máximo: olhar quase diretamente para cima
        if (pitch < -89.0f) pitch = -89.0f;  // Mínimo: olhar quase diretamente para baixo
    }
    
    updateCameraVectors();  // Recalcular vetores direcionais
}

/**
 * @brief Atualiza posição da câmara baseado no alvo e modo
 * 
 * Função legada - mantida por compatibilidade mas não usada diretamente.
 * A função calculateViewForGame() é preferida por oferecer mais controlo.
 * 
 * @param targetPos Posição do alvo (jogador)
 * @param firstPerson Se true, câmara em primeira pessoa
 * @param sideView Se true, vista lateral 2D
 */
void Camera::updatePosition(const glm::vec3& targetPos, bool firstPerson, bool sideView) {
    if (sideView) {
        // Vista lateral: câmara à direita olhando para a esquerda
        position = targetPos + glm::vec3(15.0f, 5.0f, 0.0f);
        front = glm::normalize(targetPos - position);
    } else if (firstPerson) {
        // Primeira pessoa: posição na cabeça do jogador
        position = targetPos;
        updateCameraVectors();  // Usar yaw/pitch próprios da câmara
    } else {
        // Terceira pessoa: aplicar offset rotacionado
        glm::mat4 rotMat = glm::rotate(glm::mat4(1.0f), glm::radians(yaw), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::vec3 rotatedOffset = glm::vec3(rotMat * glm::vec4(offset, 1.0f));
        position = targetPos + rotatedOffset;
        front = glm::normalize(targetPos - position);
    }
}

/**
 * @brief Atualiza vetores direcionais da câmara baseado em yaw e pitch
 * 
 * Calcula os três vetores ortogonais que definem a orientação da câmara:
 * - Front: direção para onde a câmara está a olhar
 * - Right: direção à direita da câmara
 * - Up: direção para cima da câmara
 * 
 * Usa coordenadas esféricas convertidas para cartesianas:
 * - Yaw: ângulo no plano XZ (rotação horizontal)
 * - Pitch: ângulo de elevação (rotação vertical)
 * 
 * Matemática:
 * front.x = cos(pitch) * cos(yaw)   → Componente X do vetor unitário
 * front.y = sin(pitch)              → Componente Y (altura)
 * front.z = cos(pitch) * sin(yaw)   → Componente Z do vetor unitário
 */
void Camera::updateCameraVectors() {
    glm::vec3 direction;
    direction.x = cos(glm::radians(pitch)) * cos(glm::radians(yaw));
    direction.y = sin(glm::radians(pitch));
    direction.z = cos(glm::radians(pitch)) * sin(glm::radians(yaw));
    front = glm::normalize(direction);  // Vetor unitário da direção frontal
    
    // Calcular vetor direito (perpendicular a front e worldUp)
    right = glm::normalize(glm::cross(front, worldUp));
    
    // Calcular vetor cima (perpendicular a right e front)
    up = glm::normalize(glm::cross(right, front));
}

/**
 * @brief Calcula view matrix para o jogo baseado no modo de câmara ativo
 * 
 * Esta é a função principal de configuração de câmara, chamada a cada frame.
 * Suporta três modos distintos com comportamentos específicos:
 * 
 * MODO 1: VISTA LATERAL 2D (Nível EXTRA)
 * - Câmara posicionada à frente do jogador (Z positivo)
 * - Olha de volta para o plano XY
 * - Segue jogador apenas em X e Y (Z fixo)
 * - Cria efeito de plataformas 2D clássicas
 * 
 * MODO 2: PRIMEIRA PESSOA
 * - Câmara na posição da cabeça do personagem
 * - Altura calculada baseada no bounding box do modelo
 * - Ajustes específicos para cada skin (baby monkey mais baixo)
 * - Direção controlada por yaw/pitch (rato)
 * 
 * MODO 3: TERCEIRA PESSOA (Padrão)
 * - Câmara posicionada atrás e acima do jogador
 * - Offset fixo: (2.5, 3.0, 7.0)
 * - Sempre olha para o jogador
 * - Mais adequado para navegação e gameplay
 * 
 * @param playerPos Posição atual do jogador no espaço 3D
 * @param playerSize Dimensões do hitbox do jogador
 * @param sideViewCamera Flag para ativar modo 2D (nível 6)
 * @param firstPersonMode Flag para ativar primeira pessoa (tecla V)
 * @param currentSkinIndex Índice da skin atual (0=Gorila, 1=Macaco, 2=Bebé)
 * @param currentModel Ponteiro para o modelo 3D atual (para cálculo de cabeça)
 */
void Camera::calculateViewForGame(
    const glm::vec3& playerPos,
    const glm::vec3& playerSize,
    bool sideViewCamera,
    bool firstPersonMode,
    int currentSkinIndex,
    ModelMesh* currentModel
) {
    // ========================================================================
    // MODO: VISTA LATERAL 2D (Nível 6)
    // ========================================================================
    if (sideViewCamera) {
        // Câmara frontal fixa olhando de volta para o plano XY
        // Posição: à frente do jogador (Z=20), ligeiramente acima (Y+3)
        glm::vec3 camPos = glm::vec3(playerPos.x, playerPos.y + 3.0f, 20.0f);
        viewPos = camPos;
        
        // Olhar para o jogador no plano Z=0 (achata profundidade)
        lookAtTarget = glm::vec3(playerPos.x, playerPos.y, 0.0f);
    } 
    // ========================================================================
    // MODO: PRIMEIRA PESSOA
    // ========================================================================
    else if (firstPersonMode && currentModel) {
        // --- Calcular posição da cabeça baseado no modelo 3D ---
        
        // 1. Obter centro e altura do modelo a partir do bounding box
        glm::vec3 modelCenter = (currentModel->bboxMin + currentModel->bboxMax) * 0.5f;
        float modelHeight = currentModel->bboxMax.y - currentModel->bboxMin.y;
        float targetHeight = playerSize.y;  // Altura desejada no jogo
        
        // 2. Calcular fator de escala (modelo → tamanho do jogo)
        float scaleFactor = 0.01f;  // Valor padrão pequeno
        if (modelHeight > 1e-6f) {  // Evitar divisão por zero
            scaleFactor = targetHeight / modelHeight;
        }
        
        // 3. Ajuste especial para bebé macaco (modelo mais pequeno)
        if (currentSkinIndex == 2) {
            scaleFactor *= 0.5f;  // Reduzir escala pela metade
        }
        
        // 4. Calcular altura da cabeça (topo do modelo escalado)
        float headHeight = (currentModel->bboxMax.y - modelCenter.y) * scaleFactor;
        
        // 5. Posicionar câmara ligeiramente abaixo do topo (nível dos olhos)
        glm::vec3 headOffset = glm::vec3(0.0f, headHeight - 0.3f, 0.0f);
        
        // 6. Ajuste adicional para bebé macaco (câmara mais baixa)
        if (currentSkinIndex == 2) {
            headOffset.y -= playerSize.y * 0.25f;
        }
        
        viewPos = playerPos + headOffset;  // Posição final da câmara
        
        // --- Calcular direção da visão baseado em pitch e yaw ---
        glm::vec3 direction;
        direction.x = cos(glm::radians(pitch)) * cos(glm::radians(yaw));
        direction.y = sin(glm::radians(pitch));
        direction.z = cos(glm::radians(pitch)) * sin(glm::radians(yaw));
        
        lookAtTarget = viewPos + direction;  // Ponto alvo = posição + direção
    } 
    // ========================================================================
    // MODO: TERCEIRA PESSOA (Padrão)
    // ========================================================================
    else {
        // Câmara atrás e acima do jogador
        // Offset: trás (2.5), acima (3.0), distante (7.0)
        viewPos = playerPos + offset;
        lookAtTarget = playerPos;  // Sempre olha para o jogador
    }
    
    // Atualizar variáveis internas da câmara
    position = viewPos;  // Posição atual
    front = glm::normalize(lookAtTarget - viewPos);  // Vetor de direção normalizado
}
