/**
 * @file Player.cpp
 * @brief Implementação da física e lógica do jogador
 *
 * Este ficheiro implementa todas as mecânicas do jogador:
 *  - Movimento horizontal (WASD) com deteção de colisões
 *  - Física vertical (gravidade, saltos, salto duplo)
 *  - Recolha de bananas
 *  - Rotação suave do modelo
 *  - Modos especiais (primeira pessoa, 2.5D no nível 6)
 *
 * Todas as funções estão documentadas em formato Doxygen em português de Portugal.
 */

#include "../include/Player.h"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>

// ============================================================================
/**
 * @section DEPENDÊNCIAS EXTERNAS
 * Funções e variáveis externas necessárias para a física do jogador.
 */
// ============================================================================
extern bool checkCollision(const glm::vec3 &pos1, const glm::vec3 &size1, const glm::vec3 &pos2, const glm::vec3 &size2);
extern std::vector<Platform> platforms;

/**
 * @brief Construtor do jogador
 *
 * Inicializa todos os atributos com valores padrão:
 *  - Posição inicial: (0, 2, 0)
 *  - Velocidade zero
 *  - Tamanho: 1x2x1 (largura x altura x profundidade)
 *  - Velocidade de movimento: 8 unidades/segundo
 *  - Força de salto: 12 unidades/segundo
 */
Player::Player()
        : position(0.0f, 2.0f, 0.0f),      // Posição inicial ligeiramente acima do chão
            velocity(0.0f),                   // Sem movimento inicial
            size(1.0f, 2.0f, 1.0f),          // Hitbox: 1 largo, 2 alto, 1 profundo
            rotation(0.0f),                   // Sem rotação inicial
            targetRotation(0.0f),             // Rotação alvo (para interpolação)
            speed(8.0f),                      // Velocidade de corrida
            jumpSpeed(12.0f),                 // Impulso inicial do salto
            onGround(false),                  // No ar inicialmente
            bananaInventory(0),               // Sem bananas
            hasUsedDoubleJump(false) {        // Salto duplo disponível
}

/**
 * @brief Atualiza estado do jogador a cada frame
 * 
 * Atualmente apenas processa a rotação suave do modelo.
 * A rotação é interpolada gradualmente entre o ângulo atual e o alvo
 * para criar uma transição visual suave quando o jogador muda de direção.
 * 
 * Processo:
 * 1. Calcular diferença entre rotação atual e alvo
 * 2. Normalizar diferença para [-180°, 180°] (caminho mais curto)
 * 3. Interpolar com velocidade de 10 rad/s
 * 
 * @param deltaTime Tempo desde o último frame (para movimento independente de FPS)
 * @param gravity Força da gravidade (não usado atualmente)
 * @param currentLevel Nível atual (não usado atualmente)
 */
/**
 * @details
 * Atualiza a rotação do modelo do jogador de forma suave, interpolando entre o ângulo atual e o alvo.
 *
 * @param deltaTime Tempo desde o último frame.
 * @param gravity Valor da gravidade (não usado nesta função).
 * @param currentLevel Nível atual (não usado nesta função).
 */
void Player::update(float deltaTime, float gravity, int currentLevel) {
    // Rotação suave do modelo
    float rotSpeed = 10.0f;  // Velocidade de rotação (radianos/segundo)
    float rotDiff = targetRotation - rotation;  // Diferença angular
    // Normalizar para intervalo [-180°, 180°] (caminho mais curto)
    while (rotDiff > 180.0f) rotDiff -= 360.0f;
    while (rotDiff < -180.0f) rotDiff += 360.0f;
    // Interpolar rotação suavemente
    rotation += rotDiff * rotSpeed * deltaTime;
}

/**
 * @brief Processa física vertical: gravidade e colisões com plataformas
 * 
 * Este método é o coração do sistema de física vertical:
 * - Aplica gravidade constante
 * - Calcula nova posição Y baseada em velocidade
 * - Deteta colisões com plataformas usando AABB (Axis-Aligned Bounding Box)
 * - Coloca jogador em cima da plataforma quando aterra
 * - Suporta plataformas intermitentes (apenas colide se visível)
 * 
 * Colisão de aterragem:
 * - Só aterra se estiver a cair (velocity.y < 0)
 * - Só aterra se estiver acima da plataforma
 * - Posição ajustada para ficar exatamente em cima
 * - Velocidade vertical resetada a zero
 * 
 * Colisão de teto:
 * - Se subir para dentro de plataforma (velocity.y > 0)
 * - Posição ajustada para ficar abaixo da plataforma
 * - Velocidade vertical resetada (impede subir mais)
 * 
 * @param deltaTime Tempo desde o último frame
 * @param gravity Aceleração gravitacional (unidades/segundo²)
 * @param platforms Vector com todas as plataformas do nível
 * @param platformIndex [out] Índice da plataforma onde o jogador está (-1 se no ar)
 */
void Player::processVerticalPhysics(float deltaTime, float gravity, const std::vector<Platform>& platforms, int& platformIndex) {
    // Aplicar gravidade (acelera para baixo)
    velocity.y -= gravity * deltaTime;
    
    // Calcular nova posição Y baseada na velocidade vertical
    glm::vec3 newPos = position;
    newPos.y += velocity.y * deltaTime;
    
    // Resetar flags de estado
    onGround = false;           // Assume no ar até provar o contrário
    bool verticalCollision = false;
    platformIndex = -1;         // Sem plataforma associada
    
    // Verificar colisão com cada plataforma
    for (size_t platIdx = 0; platIdx < platforms.size(); platIdx++) {
        auto &plat = platforms[platIdx];
        
        // Ignorar plataformas intermitentes que estão invisíveis
        if (plat.isBlinking && !plat.isVisible) continue;
        
        // Deteção de colisão AABB (Axis-Aligned Bounding Box)
        if (checkCollision(newPos, size, plat.pos, plat.size)) {
            verticalCollision = true;
            
            // ============================================================
            // COLISÃO DE ATERRAGEM (cair em cima da plataforma)
            // ============================================================
            if (velocity.y < 0 && newPos.y > plat.pos.y) {
                // Posicionar jogador exatamente em cima da plataforma
                // Cálculo: topo da plataforma + metade da altura da plataforma + metade da altura do jogador
                position.y = plat.pos.y + plat.size.y/2 + size.y/2;
                velocity.y = 0;         // Parar movimento vertical
                onGround = true;        // Jogador está no chão
                platformIndex = platIdx; // Guardar índice da plataforma
                break;  // Primeira plataforma encontrada é suficiente
            } 
            // ============================================================
            // COLISÃO DE TETO (bater com a cabeça)
            // ============================================================
            else if (velocity.y > 0) {
                // Posicionar jogador abaixo da plataforma
                position.y = plat.pos.y - plat.size.y/2 - size.y/2 - 0.01f;
                velocity.y = 0;  // Parar movimento ascendente
                break;
            }
        }
    }
    
    // Se não houve colisão, aplicar o movimento calculado
    if (!verticalCollision) {
        position.y = newPos.y;
    }
}

/**
 * @brief Processa input de salto e salto duplo
 * 
 * Sistema de saltos com duas mecânicas:
 * 
 * SALTO NORMAL:
 * - Apenas quando no chão (onGround == true)
 * - Aplica impulso vertical (jumpSpeed = 12 unidades/s)
 * - Reseta flag de salto duplo
 * 
 * SALTO DUPLO:
 * - Apenas quando no ar (!onGround)
 * - Requer pelo menos 1 banana no inventário
 * - Consome 1 banana
 * - Só pode ser usado uma vez por salto
 * - Aplica mesmo impulso que salto normal
 * 
 * Debouncing:
 * - Usa variável spacePrev para detetar edge (momento de pressionar)
 * - Evita saltos contínuos enquanto tecla mantida pressionada
 * 
 * @param window Janela GLFW para ler input
 * @param spacePrev [in/out] Estado anterior da tecla Espaço (para debouncing)
 */
void Player::handleJump(GLFWwindow* window, bool& spacePrev) {
    bool spaceNow = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
    
    // Detetar edge (transição de não-pressionado para pressionado)
    if (spaceNow && !spacePrev) {
        // ================================================================
        // SALTO NORMAL (no chão)
        // ================================================================
        if (onGround) {
            velocity.y = jumpSpeed;      // Aplicar impulso vertical
            onGround = false;            // Jogador agora está no ar
            hasUsedDoubleJump = false;   // Resetar salto duplo disponível
        } 
        // ================================================================
        // SALTO DUPLO (no ar com banana)
        // ================================================================
        else if (bananaInventory > 0 && !hasUsedDoubleJump) {
            velocity.y = jumpSpeed;      // Aplicar impulso vertical
            bananaInventory -= 1;        // Consumir 1 banana
            hasUsedDoubleJump = true;    // Marcar como usado
        }
    }
    
    spacePrev = spaceNow;  // Guardar estado para próximo frame
}

/**
 * @brief Verifica e processa recolha de bananas
 * 
 * Itera por todas as bananas do nível e verifica proximidade:
 * - Ignora bananas já coletadas
 * - Calcula distância 3D euclidiana entre jogador e banana
 * - Se distância < 1.3 unidades: banana é coletada
 * - Marca banana como coletada
 * - Incrementa inventário do jogador
 * 
 * Raio de coleta (1.3 unidades):
 * - Maior que o tamanho do jogador para coleta intuitiva
 * - Permite alguma margem de erro no posicionamento
 * 
 * @param bananaPos Posições de todas as bananas do nível
 * @param collected [in/out] Vector de flags indicando quais bananas foram coletadas
 */
void Player::checkBananaCollection(const std::vector<glm::vec3>& bananaPos, std::vector<bool>& collected) {
    for (size_t bi = 0; bi < bananaPos.size(); ++bi) {
        // Saltar bananas já coletadas
        if (collected[bi]) continue;
        
        // Calcular distância euclidiana 3D
        float d = glm::distance(position, bananaPos[bi]);
        
        // Verificar se está dentro do raio de coleta
        if (d < 1.3f) {
            collected[bi] = true;     // Marcar como coletada
            bananaInventory += 1;     // Adicionar ao inventário
        }
    }
}

/**
 * @brief Processa movimento horizontal do jogador com deteção de colisões
 * 
 * Sistema complexo de movimento que suporta:
 * - Movimento relativo à câmara (primeira pessoa) ou absoluto (terceira pessoa)
 * - Modo 2.5D especial para nível 6 (apenas eixo X)
 * - Deteção de colisões separada para cada eixo (X e Z)
 * - Rotação automática do modelo na direção do movimento
 * 
 * MODOS DE MOVIMENTO:
 * 
 * 1. Terceira Pessoa (padrão):
 *    - Forward = (0, 0, -1) - sempre para norte
 *    - Right = (1, 0, 0) - sempre para este
 *    - Movimento fixo nos eixos mundiais
 * 
 * 2. Primeira Pessoa:
 *    - Forward calculado baseado no yaw da câmara
 *    - Right perpendicular ao forward
 *    - Movimento relativo à direção da câmara
 * 
 * 3. Modo 2.5D (Nível 6):
 *    - Bloqueia movimento em Z (profundidade)
 *    - Força posição Z = 0
 *    - Cria efeito de plataformas clássicas
 * 
 * DETEÇÃO DE COLISÕES:
 * - Teste separado para X e Z (permite deslizar ao longo de paredes)
 * - Ignora colisões se jogador está em cima da plataforma
 * - Respeita plataformas intermitentes (invisíveis não colidem)
 * 
 * @param window Janela GLFW para ler input
 * @param deltaTime Tempo desde último frame
 * @param firstPersonMode Se true, movimento relativo à câmara
 * @param cameraYaw Rotação horizontal da câmara (graus)
 * @param currentLevel Nível atual (para modo 2.5D no nível 6)
 */
void Player::processMovement(GLFWwindow* window, float deltaTime, bool firstPersonMode, float cameraYaw, int currentLevel) {
    glm::vec3 dir(0.0f);  // Vetor de direção do movimento
    
    // Ler input do teclado (WASD)
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) dir.z -= 1.0f;  // Para trás
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) dir.z += 1.0f;  // Para frente
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) dir.x -= 1.0f;  // Esquerda
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) dir.x += 1.0f;  // Direita
    
    // ====================================================================
    // MODO ESPECIAL: Nível 6 - 2.5D (apenas movimento horizontal)
    // ====================================================================
    if (currentLevel == 6) {
        dir.z = 0.0f;      // Bloquear movimento em profundidade
        position.z = 0.0f; // Forçar posição Z = 0
    }
    
    // Apenas processar se houver input de movimento
    if (dir != glm::vec3(0.0f)) {
        float moveSpeed = speed * deltaTime;  // Velocidade * deltaTime = distância
        glm::vec3 forward, right;
        
        // ================================================================
        // CALCULAR VETORES DE MOVIMENTO BASEADO NO MODO
        // ================================================================
        if (firstPersonMode) {
            // Primeira pessoa: movimento relativo à direção da câmara
            forward = glm::normalize(glm::vec3(
                cos(glm::radians(cameraYaw)),  // Componente X baseado em yaw
                0.0f,                          // Sem movimento vertical
                sin(glm::radians(cameraYaw))   // Componente Z baseado em yaw
            ));
            // Vetor direito: perpendicular ao forward
            right = glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));
        } else {
            // Terceira pessoa: eixos fixos do mundo
            forward = glm::vec3(0.0f, 0.0f, -1.0f);  // Norte (Z negativo)
            right = glm::vec3(1.0f, 0.0f, 0.0f);     // Este (X positivo)
        }
        
        // Combinar vetores direcionais com input
        glm::vec3 movement = (forward * dir.z + right * dir.x) * moveSpeed;
        
        // ================================================================
        // TESTE DE COLISÃO EIXO X (esquerda/direita)
        // ================================================================
        glm::vec3 newPosX = position;
        newPosX.x += movement.x;
        
        bool canMoveX = true;
        for (auto &plat : platforms) {
            // Ignorar plataformas intermitentes invisíveis
            if (plat.isBlinking && !plat.isVisible) continue;
            
            if (checkCollision(newPosX, size, plat.pos, plat.size)) {
                // Calcular se jogador está em cima da plataforma
                float platTop = plat.pos.y + plat.size.y / 2.0f;
                float playerBottom = position.y - size.y / 2.0f;
                
                // Permitir movimento se está em cima (deslizar na plataforma)
                if (!(playerBottom >= platTop - 0.1f && playerBottom <= platTop + 0.5f)) {
                    canMoveX = false;  // Bloquear movimento (colisão lateral)
                    break;
                }
            }
        }
        
        // Aplicar movimento em X se permitido
        if (canMoveX) {
            position.x = newPosX.x;
        }
        
        // ================================================================
        // TESTE DE COLISÃO EIXO Z (frente/trás)
        // ================================================================
        glm::vec3 newPosZ = position;
        newPosZ.z += movement.z;
        
        bool canMoveZ = true;
        for (auto &plat : platforms) {
            // Ignorar plataformas intermitentes invisíveis
            if (plat.isBlinking && !plat.isVisible) continue;
            
            if (checkCollision(newPosZ, size, plat.pos, plat.size)) {
                // Calcular se jogador está em cima da plataforma
                float platTop = plat.pos.y + plat.size.y / 2.0f;
                float playerBottom = position.y - size.y / 2.0f;
                
                // Permitir movimento se está em cima (deslizar na plataforma)
                if (!(playerBottom >= platTop - 0.1f && playerBottom <= platTop + 0.5f)) {
                    canMoveZ = false;  // Bloquear movimento (colisão lateral)
                    break;
                }
            }
        }
        
        // Aplicar movimento em Z se permitido
        if (canMoveZ) {
            position.z = newPosZ.z;
        }
        
        // ================================================================
        // ATUALIZAR ROTAÇÃO DO MODELO (apenas terceira pessoa)
        // ================================================================
        if (!firstPersonMode) {
            // Calcular ângulo baseado na direção do movimento
            // atan2(x, z) retorna ângulo em radianos, convertido para graus
            // Sinal negativo para corresponder ao sistema de coordenadas
            targetRotation = -atan2(dir.x, dir.z) * 180.0f / 3.14159265f;
        }
    }
}

/**
 * @brief Executa um salto simples (método legado)
 * 
 * Função auxiliar que encapsula lógica de salto básico.
 * Atualmente não usada diretamente (handleJump é preferida).
 * Mantida por compatibilidade.
 */
void Player::jump() {
    if (onGround) {
        velocity.y = jumpSpeed;     // Aplicar impulso vertical
        onGround = false;            // Marcar como no ar
        hasUsedDoubleJump = false;   // Resetar salto duplo
    }
}

/**
 * @brief Executa salto duplo (método legado)
 * 
 * Função auxiliar para salto duplo.
 * Atualmente não usada diretamente (handleJump é preferida).
 * Mantida por compatibilidade.
 */
void Player::doubleJump() {
    if (!onGround && bananaInventory > 0 && !hasUsedDoubleJump) {
        velocity.y = jumpSpeed;      // Aplicar impulso
        bananaInventory--;           // Consumir banana
        hasUsedDoubleJump = true;    // Marcar como usado
    }
}

/**
 * @brief Verifica colisão com uma plataforma específica (método legado)
 * 
 * Função mais antiga de deteção de colisões.
 * Substituída por processVerticalPhysics() que é mais robusta.
 * Mantida por compatibilidade mas não é chamada atualmente.
 * 
 * @param platform Plataforma para verificar colisão
 * @param deltaTime Tempo desde último frame
 * @return true se houve colisão, false caso contrário
 */
bool Player::checkPlatformCollision(const Platform& platform, float deltaTime) {
    glm::vec3 nextPos = position + velocity * deltaTime;
    
    if (checkCollision(nextPos, size, platform.pos, platform.size)) {
        // Colisão vertical (aterragem)
        if (velocity.y < 0.0f && position.y >= platform.pos.y + platform.size.y / 2.0f) {
            position.y = platform.pos.y + platform.size.y / 2.0f + size.y / 2.0f;
            velocity.y = 0.0f;
            onGround = true;
            return true;
        }
        
        // Colisão horizontal
        if (std::abs(nextPos.x - platform.pos.x) > std::abs(position.x - platform.pos.x)) {
            velocity.x = 0.0f;
        }
        if (std::abs(nextPos.z - platform.pos.z) > std::abs(position.z - platform.pos.z)) {
            velocity.z = 0.0f;
        }
        return true;
    }
    
    return false;
}

/**
 * @brief Reseta o jogador para posição inicial
 * 
 * Chamado quando:
 * - Nível é reiniciado (tecla R)
 * - Jogador cai fora do mapa (y < -20)
 * - Nível é iniciado pela primeira vez
 * 
 * Reseta todos os atributos para estado inicial:
 * - Posição = posição de spawn fornecida
 * - Velocidade = zero
 * - Rotação = zero
 * - Flags de física resetadas
 * - Inventário de bananas limpo
 * 
 * @param startPos Posição onde o jogador deve spawnar
 */
void Player::reset(const glm::vec3& startPos) {
    position = startPos;               // Definir nova posição
    velocity = glm::vec3(0.0f);        // Parar todo o movimento
    rotation = 0.0f;                   // Resetar rotação do modelo
    targetRotation = 0.0f;             // Resetar rotação alvo
    onGround = false;                  // Assume no ar (vai cair na plataforma)
    bananaInventory = 0;               // Limpar inventário
    hasUsedDoubleJump = false;         // Resetar salto duplo
}

