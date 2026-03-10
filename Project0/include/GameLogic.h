// Guard de inclusão para evitar múltiplas definições
#ifndef GAMELOGIC_H
#define GAMELOGIC_H

// Biblioteca de matemática vetorial 3D
#include <glm/glm.hpp>
// Contêiner dinâmico para vetores
#include <vector>
// Biblioteca para strings C++
#include <string>
// Gerador de números aleatórios
#include <random>
// Contêiner para conjuntos únicos
#include <set>
// Biblioteca para carregar imagens PNG
#include "lodepng.h"

// Declaração forward da classe Player
class Player;

/**
 * @brief Estrutura que representa um modelo 3D carregado
 *
 * Contém VAO, número de vértices, bounding box, textura e flag de textura.
 */
struct ModelMesh {
    unsigned int VAO;          ///< Vertex Array Object (ID OpenGL)
    unsigned int vertexCount;  ///< Número de vértices no modelo
    glm::vec3 bboxMin;         ///< Canto mínimo da bounding box
    glm::vec3 bboxMax;         ///< Canto máximo da bounding box
    unsigned int textureID;    ///< ID da textura OpenGL (0 se sem textura)
    bool hasTexture;           ///< True se o modelo tem textura aplicada
};


// Flag global: true se modo primeira pessoa ativo
extern bool firstPersonMode;
// Flag para debounce da tecla V (troca de câmara)
extern bool vKeyPrev;
// Flag global: true se vista lateral (2D) ativa
extern bool sideViewCamera;

// Posição da luz direcional no mundo
extern glm::vec3 lightPos;
// Cor da luz (RGB 0-1)
extern glm::vec3 lightColor;

/**
 * @brief Enumeração dos estados possíveis do jogo
 */
enum GameState {
    MENU,          ///< Menu principal
    SKIN_SELECT,   ///< Seleção de skin/modelo do jogador
    LEVEL_SELECT,  ///< Seleção de nível
    INSTRUCTIONS,  ///< Ecrã de instruções
    PLAYING,       ///< A jogar
    PAUSED         ///< Jogo pausado
};
// Estado atual do jogo
extern GameState gameState;
// Opção selecionada no menu principal (0-2)
extern int menuSelectedOption;
// Número total de opções no menu
extern const int MENU_OPTIONS;
// Opção selecionada no menu de skins (0-N)
extern int skinSelectedOption;
// Número total de skins disponíveis
extern const int SKIN_OPTIONS;
// Nível selecionado no menu de níveis
extern int levelSelectedOption;
// Flag para debounce da tecla Enter
extern bool enterKeyPrev;
// Flag para debounce da tecla seta cima
extern bool upKeyPrev;
// Flag para debounce da tecla seta baixo
extern bool downKeyPrev;

// Nível atual a ser jogado (1-MAX_LEVELS)
extern int currentLevel;
// Número máximo de níveis disponíveis
extern const int MAX_LEVELS;
// Flag: true quando todos os níveis foram completados
extern bool gameFinished;
// Flag: true quando o nível atual foi completado
extern bool levelCompleted;
// Timestamp do início do nível atual
extern float levelStartTime;
// Tempo total que demorou a completar o nível
extern float levelCompletionTime;
// Contador de mortes do jogador no nível atual
extern int playerDeaths;

/**
 * @brief Estrutura que define configuração de um nível
 *
 * Permite parametrizar geração procedural de plataformas, cor, nome e modo especial.
 */
struct LevelConfig {
    int platformCount;              ///< Número de plataformas a gerar
    float maxDistance;              ///< Distância máxima entre plataformas
    float maxHeightVariation;       ///< Variação máxima de altura entre plataformas
    float maxLateralVariation;      ///< Variação máxima lateral (X/Z)
    float difficultyMultiplier;     ///< Multiplicador de dificuldade geral
    glm::vec3 levelColor;           ///< Cor tema do nível
    std::string levelName;          ///< Nome do nível (ex: "Nível 1")
    bool isSuperMarioMode;          ///< True se modo Super Mario (2D)
};
// Vetor com todas as configurações dos níveis
extern std::vector<LevelConfig> levelConfigs;

// Vetor com posições de todas as plataformas (usado para pathfinding)
extern std::vector<glm::vec3> platformPositions;

/**
 * @brief Estrutura que representa uma plataforma no jogo
 *
 * Inclui posição, tamanho, cor, flags de movimento, textura e piscagem.
 */
struct Platform {
    glm::vec3 pos;                    ///< Posição central (x, y, z)
    glm::vec3 size;                   ///< Dimensões (largura, altura, profundidade)
    glm::vec3 color;                  ///< Cor RGB (0-1) se sem textura
    bool isGoalPlatform;              ///< True se é a plataforma final do nível
    bool isMoving;                    ///< True se plataforma se move
    glm::vec3 moveDirection;          ///< Direção do movimento (normalizada)
    float moveSpeed;                  ///< Velocidade de movimento
    glm::vec3 moveStartPos;           ///< Posição inicial do movimento
    float moveDistance;               ///< Distância total a percorrer
    float moveProgress;               ///< Progresso atual (0-1)
    bool requiresBanana;              ///< True se precisa banana para aparecer
    bool isBlinking;                  ///< True se pisca (aparece/desaparece)
    float blinkTimer;                 ///< Temporizador para controlar piscagem
    float blinkInterval;              ///< Intervalo visível (segundos)
    float blinkIntervalInvisible;     ///< Intervalo invisível (segundos)
    bool isVisible;                   ///< True se visível neste momento
    unsigned int textureID;           ///< ID da textura OpenGL (0 se sem textura)
    bool hasTexture;                  ///< True se tem textura aplicada
};

// Vetor com todas as plataformas do nível atual
extern std::vector<Platform> platforms;
// Índice da plataforma onde o jogador está (-1 se no ar)
extern int playerOnPlatformIndex;

// Gerador de números aleatórios (hardware random)
extern std::random_device rd;
// Motor Mersenne Twister para geração de números pseudo-aleatórios
extern std::mt19937 gen;

extern ModelMesh bananaModel;
extern std::vector<glm::vec3> bananaPositions;
extern std::vector<bool> bananaCollected;

// Modelo 3D da banana (coletável)
extern ModelMesh bananaModel;
// Vetor com posições de todas as bananas no nível
extern std::vector<glm::vec3> bananaPositions;
// Vetor que indica quais bananas já foram coletadas (true = coletada)
extern std::vector<bool> bananaCollected;
// Flag para debounce da tecla espaço (salto)
extern bool spacePrev;
// ID da textura do chão rochoso
extern unsigned int rockGroundTexID;

// Distância máxima que o jogador consegue saltar horizontalmente
extern float maxJumpDistance;
// Altura máxima que o jogador consegue alcançar num salto
extern float maxJumpHeight;
// Controlo de movimento no ar (0-1, quanto maior mais controlo)
extern float airControl;

// Modelo 3D da palmeira (decoração)
extern ModelMesh palmTreeModel;

// VAO do cubo do skybox
extern unsigned int skyboxVAO;
// ID da textura do skybox (cube map)
extern unsigned int skyboxTexture;

// Vetor com todos os modelos disponíveis para o jogador
extern std::vector<ModelMesh> availableModels;

// Mensagem atual a mostrar no ecrã (ex: "Level Complete!")
extern std::string displayMessage;
// Tempo há quanto a mensagem está a ser mostrada
extern float messageDisplayTime;
// Duração total de exibição de uma mensagem (segundos)
extern const float MESSAGE_DURATION;
// Flag: true para mostrar mensagem inicial do nível
extern bool showStartMessage;
// Flag: true para mostrar mensagem de morte
extern bool showDeathMessage;

// Modelo 3D do macaco adulto
extern ModelMesh monkeyModel;
// Modelo 3D do macaco bebé
extern ModelMesh babyMonkeyModel;

// Funções de gestão do jogo

/**
 * @brief Carrega modelo .obj a partir de ficheiro usando Assimp
 * @param path Caminho para o ficheiro OBJ
 * @return Estrutura ModelMesh preenchida
 */
ModelMesh loadOBJ(const std::string& path);
/**
 * @brief Verifica colisão AABB entre duas caixas 3D
 * @param pos1 Posição do centro da primeira caixa
 * @param size1 Tamanho da primeira caixa
 * @param pos2 Posição do centro da segunda caixa
 * @param size2 Tamanho da segunda caixa
 * @return True se houver colisão
 */
bool checkCollision(const glm::vec3 &pos1, const glm::vec3 &size1, const glm::vec3 &pos2, const glm::vec3 &size2);
/**
 * @brief Verifica se é fisicamente possível saltar de uma posição para outra
 * @param fromPos Posição inicial
 * @param toPos Posição de destino
 * @param maxDist Distância máxima do salto
 * @param maxHeight Altura máxima do salto
 * @return True se o salto for possível
 */
bool isJumpPossible(const glm::vec3 &fromPos, const glm::vec3 &toPos, float maxDist, float maxHeight);
/**
 * @brief Inicializa todas as configurações dos níveis (dificuldade, cores, etc)
 */
void initializeLevelConfigs();
/**
 * @brief Gera o caminho de plataformas para um nível específico
 * @param level Índice do nível
 * @param rockTexID ID da textura de plataformas intermitentes (opcional)
 */
void generateLevelPath(int level, unsigned int rockTexID = 0);
/**
 * @brief Atualiza posição de plataformas móveis e piscantes a cada frame
 * @param deltaTime Tempo desde o último frame
 * @param player Referência ao jogador
 */
void updateMovingPlatforms(float deltaTime, Player& player);
/**
 * @brief Reinicia o nível atual (posição do jogador, bananas, tempo)
 * @param player Referência ao jogador
 */
void resetLevel(Player& player);
/**
 * @brief Inicia um novo jogo (nível 1, estatísticas a zero)
 * @param player Referência ao jogador
 */
void startGame(Player& player);

#endif // GAMELOGIC_H
