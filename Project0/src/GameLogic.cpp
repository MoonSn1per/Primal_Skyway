/*
 * GameLogic.cpp
 * 
 * Gestão da lógica principal do jogo:
 * - Geração procedural de níveis com plataformas
 * - Sistema de física (colisões, movimento de plataformas)
 * - Controlo de estados (menu, jogo, pausa)
 * - Configuração de níveis e progressão
 */

#include "../include/GameLogic.h"
#include "../include/Player.h"
#include <iostream>
#include <limits>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <GL/glew.h>
#include <GLFW/glfw3.h>

// ============================================================================
// VARIÁVEIS GLOBAIS - ESTADO DO JOGO
// ============================================================================


/**
 * @name Variáveis globais do estado do jogo
 * @{
 */
/// Indica se o modo primeira pessoa está ativo
bool firstPersonMode = false;
/// Guarda o estado anterior da tecla V (para alternar modo de câmara)
bool vKeyPrev = false;
/// Ativa a vista lateral 2D (nível 6)
bool sideViewCamera = false;

/// Posição da luz principal da cena
glm::vec3 lightPos(10.0f, 30.0f, 10.0f);
/// Cor da luz principal (ligeiramente amarelada)
glm::vec3 lightColor(1.0f, 0.95f, 0.8f);

/// Estado atual do jogo (menu, a jogar, etc.)
GameState gameState = MENU;
/// Opção atualmente selecionada no menu principal
int menuSelectedOption = 0;
/// Número total de opções no menu
const int MENU_OPTIONS = 4;
/// Opção de skin selecionada
int skinSelectedOption = 0;
/// Número de skins disponíveis
const int SKIN_OPTIONS = 2;
/// Opção de nível selecionada
int levelSelectedOption = 0;
/// Estado anterior das teclas de navegação
bool enterKeyPrev = false;
bool upKeyPrev = false;
bool downKeyPrev = false;

/// Nível atual
int currentLevel = 1;
/// Número máximo de níveis
const int MAX_LEVELS = 6;
/// Indica se o jogo foi terminado
bool gameFinished = false;
/// Indica se o nível atual foi concluído
bool levelCompleted = false;
/// Tempo de início do nível
float levelStartTime = 0.0f;
/// Tempo de conclusão do nível
float levelCompletionTime = 0.0f;
/// Número de mortes do jogador
int playerDeaths = 0;

/// Configurações de cada nível
std::vector<LevelConfig> levelConfigs;

/// Posições das plataformas
std::vector<glm::vec3> platformPositions;
/// Lista de plataformas
std::vector<Platform> platforms;
/// Índice da plataforma onde o jogador está
int playerOnPlatformIndex = -1;

/// Gerador de números aleatórios
std::random_device rd;
std::mt19937 gen(rd());

/// Modelo da banana (colecionável)
ModelMesh bananaModel;
/// Posições das bananas
std::vector<glm::vec3> bananaPositions;
/// Estado de recolha das bananas
std::vector<bool> bananaCollected;
/// Estado anterior da tecla espaço
bool spacePrev = false;
/// Textura para plataformas intermitentes
unsigned int rockGroundTexID = 0;

/// Parâmetros de física do salto
float maxJumpDistance = 7.0f;
float maxJumpHeight = 4.0f;
float airControl = 0.5f;

/// Modelos 3D decorativos
ModelMesh palmTreeModel;
ModelMesh monkeyModel;
ModelMesh babyMonkeyModel;

/// Skybox (VAO e textura)
unsigned int skyboxVAO = 0;
unsigned int skyboxTexture = 0;

/// Modelos disponíveis para seleção
std::vector<ModelMesh> availableModels;

/// Mensagens temporárias no ecrã
std::string displayMessage = "";
/// Tempo de exibição da mensagem
float messageDisplayTime = 0.0f;
/// Duração padrão das mensagens
const float MESSAGE_DURATION = 3.0f;
/// Flags para mostrar mensagens de início/morte
bool showStartMessage = true;
bool showDeathMessage = false;
/** @} */

// ============================================================================
// FUNÇÕES AUXILIARES
// ============================================================================

/**
 * @brief Carrega um modelo 3D em formato OBJ usando a biblioteca Assimp
 *
 * Processa vértices, normais, coordenadas de textura e extrai a textura difusa se existir.
 * Cria o VAO e VBO para renderização OpenGL e calcula o bounding box do modelo.
 *
 * @param path Caminho para o ficheiro OBJ
 * @return Estrutura ModelMesh com VAO, VBO, bounding box e contagem de vértices
 */
ModelMesh loadOBJ(const std::string& path) {
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(path, aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_GenNormals);

    if(!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
        std::cerr << "ERRO ASSIMP: " << importer.GetErrorString() << std::endl;
        return {0, 0, glm::vec3(0.0f), glm::vec3(0.0f)};
    }

    std::vector<float> vertices;
    glm::vec3 bboxMin(std::numeric_limits<float>::max());
    glm::vec3 bboxMax(std::numeric_limits<float>::lowest());

    // Extrair textura difusa do material
    std::string diffuseTex;
    for (unsigned int i = 0; i < scene->mNumMaterials; ++i) {
        aiMaterial* mat = scene->mMaterials[i];
        if (mat->GetTextureCount(aiTextureType_DIFFUSE) > 0) {
            aiString texPath;
            if (mat->GetTexture(aiTextureType_DIFFUSE, 0, &texPath) == AI_SUCCESS) {
                diffuseTex = texPath.C_Str();
                break;
            }
        }
    }

    // Processar todas as meshes
    for (unsigned int m = 0; m < scene->mNumMeshes; ++m) {
        aiMesh* mesh = scene->mMeshes[m];
        for (unsigned int f = 0; f < mesh->mNumFaces; ++f) {
            aiFace &face = mesh->mFaces[f];
            for (unsigned int i = 0; i < face.mNumIndices; ++i) {
                unsigned int idx = face.mIndices[i];
                glm::vec3 p(mesh->mVertices[idx].x, mesh->mVertices[idx].y, mesh->mVertices[idx].z);
                float u = 0.0f, v = 0.0f;
                if (mesh->HasTextureCoords(0)) {
                    u = mesh->mTextureCoords[0][idx].x;
                    v = mesh->mTextureCoords[0][idx].y;
                }
                vertices.push_back(p.x);
                vertices.push_back(p.y);
                vertices.push_back(p.z);
                if (mesh->HasNormals()) {
                    glm::vec3 n(mesh->mNormals[idx].x, mesh->mNormals[idx].y, mesh->mNormals[idx].z);
                    vertices.push_back(n.x);
                    vertices.push_back(n.y);
                    vertices.push_back(n.z);
                } else {
                    vertices.push_back(0.0f);
                    vertices.push_back(1.0f);
                    vertices.push_back(0.0f);
                }
                vertices.push_back(u);
                vertices.push_back(v);
                bboxMin = glm::min(bboxMin, p);
                bboxMax = glm::max(bboxMax, p);
            }
        }
    }

    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(1);

    unsigned int vcount = (unsigned int)(vertices.size() / 8);

    unsigned int texID = 0;
    bool hasTex = false;
    unsigned w = 0, h = 0;
    std::vector<unsigned char> image;
    unsigned err = 1;

    auto tryLoad = [&](const std::string &path) {
        image.clear();
        unsigned ww = 0, hh = 0;
        unsigned e = lodepng::decode(image, ww, hh, path);
        if (e == 0 && !image.empty()) {
            w = ww; h = hh; err = 0; return true;
        }
        return false;
    };

    if (!diffuseTex.empty()) {
        std::string texPath = std::string("assets/textures/") + diffuseTex;
        tryLoad(texPath);
    }

    if (err != 0) {
        std::vector<std::string> candidates = {
            "assets/textures/Gorilla_Quad_Diffuse.png",
            "assets/textures/Gorilla_Tris_Diffuse.png",
            "assets/textures/Gorilla_Quad_Diffuse.PNG",
            "assets/textures/Gorilla_Tris_Diffuse.PNG"
        };
        for (auto &c : candidates) {
            if (tryLoad(c)) break;
        }
    }

    if (err == 0 && !image.empty()) {
        glGenTextures(1, &texID);
        glBindTexture(GL_TEXTURE_2D, texID);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, image.data());
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        hasTex = true;
    }

    return {VAO, vcount, bboxMin, bboxMax, texID, hasTex};
}

// Deteta colisão entre duas caixas (AABB - Axis-Aligned Bounding Box)
// Verifica interseção nos três eixos (X, Y, Z)
bool checkCollision(const glm::vec3 &pos1, const glm::vec3 &size1, const glm::vec3 &pos2, const glm::vec3 &size2) {
    float playerMinX = pos1.x - size1.x / 2.0f;
    float playerMaxX = pos1.x + size1.x / 2.0f;
    float playerMinY = pos1.y - size1.y / 2.0f;
    float playerMaxY = pos1.y + size1.y / 2.0f;
    float playerMinZ = pos1.z - size1.z / 2.0f;
    float playerMaxZ = pos1.z + size1.z / 2.0f;

    float platMinX = pos2.x - size2.x / 2.0f;
    float platMaxX = pos2.x + size2.x / 2.0f;
    float platMinY = pos2.y - size2.y / 2.0f;
    float platMaxY = pos2.y + size2.y / 2.0f;
    float platMinZ = pos2.z - size2.z / 2.0f;
    float platMaxZ = pos2.z + size2.z / 2.0f;

    bool collisionX = playerMaxX > platMinX && playerMinX < platMaxX;
    bool collisionY = playerMaxY > platMinY && playerMinY < platMaxY;
    bool collisionZ = playerMaxZ > platMinZ && playerMinZ < platMaxZ;

    return collisionX && collisionY && collisionZ;
}

// Verifica se um salto entre duas posições é fisicamente possível
// Calcula distância horizontal e diferença de altura
bool isJumpPossible(const glm::vec3 &fromPos, const glm::vec3 &toPos, float maxDist, float maxHeight) {
    float horizontalDist = glm::distance(
        glm::vec2(fromPos.x, fromPos.z),
        glm::vec2(toPos.x, toPos.z));
    
    float heightDiff = toPos.y - fromPos.y;
    
    return horizontalDist <= maxDist && heightDiff <= maxHeight;
}

// Configura os 6 níveis do jogo
// Cada nível tem: número de plataformas, distâncias, dificuldade, cor e nome
// Nível 6 é especial: modo 2D estilo plataformas clássicas
void initializeLevelConfigs() {
    levelConfigs.push_back({5, 5.0f, 2.0f, 1.5f, 1.0f, glm::vec3(0.2f, 0.8f, 0.2f), "TUTORIAL", false});
    levelConfigs.push_back({25, 5.0f, 2.5f, 2.0f, 1.2f, glm::vec3(0.0f, 0.6f, 1.0f), "INICIANTE", false});
    levelConfigs.push_back({50, 5.0f, 3.0f, 2.5f, 1.5f, glm::vec3(1.0f, 0.8f, 0.0f), "INTERMEDIÁRIO", false});
    levelConfigs.push_back({75, 5.0f, 3.0f, 2.5f, 1.6f, glm::vec3(1.0f, 0.4f, 0.0f), "AVANÇADO", false});
    levelConfigs.push_back({80, 4.5f, 2.8f, 2.2f, 1.4f, glm::vec3(1.0f, 0.0f, 0.0f), "MESTRE", false});
    levelConfigs.push_back({30, 4.0f, 3.0f, 0.0f, 1.5f, glm::vec3(0.8f, 0.2f, 0.8f), "SUPER GORILA RUN (2D)", true});
}

// GERAÇÃO PROCEDURAL DE NÍVEIS
// 
// Nível 6: Modo 2D horizontal (estilo Super Mario)
//   - Plataformas em linha reta com variação de altura
//   - Plataformas intermitentes (aparecem/desaparecem)
//
// Níveis 1-5: Modo 3D
//   - Caminho com curvas e variação de altura
//   - Plataformas móveis (a partir do nível 2)
//   - Sistema anti-sobreposição para evitar plataformas muito próximas
//   - Bananas distribuídas estrategicamente
void generateLevelPath(int level, unsigned int rockTexID) {
    if (level < 1 || level > MAX_LEVELS)
        return;

    LevelConfig config = levelConfigs[level - 1];

    platformPositions.clear();
    platforms.clear();
    bananaPositions.clear();
    bananaCollected.clear();

    if (level == 6) {
        std::uniform_real_distribution<float> distDist(4.0f, 7.0f);
        std::uniform_real_distribution<float> sizeDist(2.0f, 4.5f);
        std::uniform_real_distribution<float> moveProb(0.0f, 1.0f);
        glm::vec3 currentPos(0.0f, 2.0f, 0.0f);

        Platform startPlatform;
        startPlatform.pos = currentPos;
        startPlatform.size = glm::vec3(6.0f, 0.5f, 4.0f);
        startPlatform.color = glm::vec3(0.2f, 0.7f, 0.2f);
        startPlatform.isGoalPlatform = false;
        startPlatform.requiresBanana = false;
        startPlatform.isMoving = false;
        startPlatform.moveSpeed = 0.0f;
        startPlatform.moveDistance = 0.0f;
        startPlatform.moveProgress = 0.0f;
        startPlatform.isBlinking = false;
        startPlatform.blinkTimer = 0.0f;
        startPlatform.blinkInterval = 2.0f;
        startPlatform.blinkIntervalInvisible = 1.0f;
        startPlatform.isVisible = true;
        startPlatform.textureID = 0;
        startPlatform.hasTexture = false;
        platforms.push_back(startPlatform);

        std::vector<float> heightLevels = {1.0f, 2.5f, 4.0f, 5.5f, 7.0f};
        int currentHeightLevel = 1;

        for (int i = 0; i < config.platformCount; i++) {
            Platform platform;
            float forwardDistance = distDist(gen);
            currentPos.x += forwardDistance;

            if (i % 3 == 0) {
                std::uniform_int_distribution<int> heightChange(-1, 1);
                int change = heightChange(gen);
                currentHeightLevel += change;
                if (currentHeightLevel < 0) currentHeightLevel = 0;
                if (currentHeightLevel >= (int)heightLevels.size()) currentHeightLevel = heightLevels.size() - 1;
            }

            currentPos.y = heightLevels[currentHeightLevel];
            platform.pos = currentPos;
            platform.size.x = sizeDist(gen);
            platform.size.y = 0.5f;
            platform.size.z = 3.0f;

            std::uniform_int_distribution<int> colorDist(0, 2);
            int colorChoice = colorDist(gen);
            switch(colorChoice) {
                case 0: platform.color = glm::vec3(0.2f, 0.7f, 0.2f); break;
                case 1: platform.color = glm::vec3(0.6f, 0.4f, 0.2f); break;
                case 2: platform.color = glm::vec3(0.5f, 0.5f, 0.5f); break;
            }

            platform.isGoalPlatform = (i == config.platformCount - 1);
            platform.requiresBanana = false;

            // Initialize texture fields first
            platform.textureID = 0;
            platform.hasTexture = false;
            platform.moveStartPos = platform.pos;

            // Level 6: No moving platforms, only normal and blinking
            platform.isMoving = false;
            platform.moveSpeed = 0.0f;
            platform.moveDistance = 0.0f;
            platform.moveProgress = 0.0f;

            // Add blinking platforms (40% chance)
            if (i > 0 && i < config.platformCount - 3 && moveProb(gen) < 0.4f) {
                platform.isBlinking = true;
                platform.blinkInterval = 1.5f + moveProb(gen) * 1.0f;  // 1.5-2.5s visible
                platform.blinkIntervalInvisible = 0.8f + moveProb(gen) * 0.7f;  // 0.8-1.5s invisible
                platform.blinkTimer = 0.0f;
                platform.isVisible = true;
                platform.color = glm::vec3(0.5f, 0.5f, 0.5f);
                // Apply rock texture to blinking platforms
                if (rockTexID != 0) {
                    platform.textureID = rockTexID;
                    platform.hasTexture = true;
                }
            } else {
                platform.isBlinking = false;
                platform.blinkTimer = 0.0f;
                platform.blinkInterval = 2.0f;
                platform.blinkIntervalInvisible = 1.0f;
                platform.isVisible = true;
            }

            if (platform.isGoalPlatform) {
                platform.color = glm::vec3(1.0f, 1.0f, 0.0f);
                platform.size.x = 8.0f;
                platform.size.z = 5.0f;
                platform.isBlinking = false;  // Goal platform never blinks
            }

            platforms.push_back(platform);

            if (i > 0 && i % 5 == 0) {
                glm::vec3 bananaPos = platform.pos;
                bananaPos.y += platform.size.y / 2.0f + 0.8f;
                bananaPos.x += (platform.size.x / 4.0f) * (moveProb(gen) * 2.0f - 1.0f);
                bananaPositions.push_back(bananaPos);
                bananaCollected.push_back(false);
            }
        }

        std::cout << "🎮 Nível 6 - SUPER GORILA RUN gerado!" << std::endl;
    } else {
        std::uniform_real_distribution<float> distDist(2.0f, config.maxDistance);
        std::uniform_real_distribution<float> heightDist(-config.maxHeightVariation, config.maxHeightVariation);
        std::uniform_real_distribution<float> lateralDist(-config.maxLateralVariation, config.maxLateralVariation);
        std::uniform_real_distribution<float> sizeDist(1.5f, 3.0f * config.difficultyMultiplier);
        std::uniform_real_distribution<float> curveDist(-0.15f * config.difficultyMultiplier,
                                                        0.15f * config.difficultyMultiplier);

        glm::vec3 currentPos(0.0f, 0.0f, 0.0f);
        glm::vec3 direction(0.0f, 0.0f, -1.0f);
        float currentCurve = 0.0f;

        Platform startPlatform;
        startPlatform.pos = glm::vec3(0.0f, 0.0f, 0.0f);
        startPlatform.size = glm::vec3(4.0f, 0.5f, 4.0f);
        startPlatform.color = glm::vec3(0.8f, 0.8f, 0.8f);
        startPlatform.isGoalPlatform = false;
        startPlatform.requiresBanana = false;
        startPlatform.isMoving = false;
        startPlatform.moveSpeed = 0.0f;
        startPlatform.moveDistance = 0.0f;
        startPlatform.moveProgress = 0.0f;
        startPlatform.isBlinking = false;
        startPlatform.blinkTimer = 0.0f;
        startPlatform.blinkInterval = 2.0f;
        startPlatform.blinkIntervalInvisible = 1.0f;
        startPlatform.isVisible = true;
        startPlatform.textureID = 0;
        startPlatform.hasTexture = false;
        platforms.push_back(startPlatform);

        glm::vec3 startPos = startPlatform.pos;
        std::set<int> platformsWithBananas;
        if (config.platformCount > 4) {
            int numBananaPlatforms = std::max(1, config.platformCount / 6);
            std::uniform_int_distribution<int> bananaDist(2, config.platformCount - 3);
            std::uniform_real_distribution<float> probDist(0.0f, 1.0f);

            int attempts = 0;
            while ((int)platformsWithBananas.size() < numBananaPlatforms && attempts < 100) {
                int idx = bananaDist(gen);
                if (platformsWithBananas.count(idx) || platformsWithBananas.count(idx - 1) || platformsWithBananas.count(idx + 1)) {
                    attempts++;
                    continue;
                }
                platformsWithBananas.insert(idx);
                attempts++;
            }
        }

        int attempts = 0;
        int maxAttempts = config.platformCount * 3;
        bool previousHadBanana = false;

        for (int i = 0; i < config.platformCount && attempts < maxAttempts; attempts++) {
            glm::vec3 newPos = currentPos;

            if (i % (10 - level) == 0 && i > 0) {
                currentCurve = curveDist(gen);
                float angle = currentCurve;
                direction = glm::rotate(glm::mat4(1.0f), angle, glm::vec3(0, 1, 0)) * glm::vec4(direction, 1.0f);
                direction = glm::normalize(direction);
            }

            float forwardDistance;
            if (previousHadBanana) {
                std::uniform_real_distribution<float> longDistDist(11.0f, 15.0f);
                forwardDistance = longDistDist(gen);
                previousHadBanana = false;
            } else {
                forwardDistance = distDist(gen);
            }
            
            float heightVariation = heightDist(gen);
            float lateralVariation = lateralDist(gen) * 1.0f;

            newPos += direction * forwardDistance;
            newPos.y += heightVariation;

            glm::vec3 perpendicular = glm::cross(direction, glm::vec3(0, 1, 0));
            newPos += perpendicular * lateralVariation;

            if (i > 0) {
                float heightDiff = newPos.y - currentPos.y;
                // Limit height variation based on level (max jump height ~2.5)
                float maxJumpHeight = (level >= 5) ? 2.2f : 3.0f;
                if (heightDiff > maxJumpHeight) {
                    newPos.y = currentPos.y + maxJumpHeight;
                }
                if (heightDiff < -4.0f) {
                    newPos.y = currentPos.y - 4.0f;
                }
            }

            if (newPos.y < 0.0f)
                newPos.y = 0.0f;
            if (newPos.y > 20.0f)
                newPos.y = 20.0f;

            bool tooCloseToStart = false;
            float minDistanceFromStart = (level == 1) ? 2.5f : 3.0f + (level - 1) * 0.3f;

            float distanceFromStart = glm::distance(
                glm::vec2(newPos.x, newPos.z),
                glm::vec2(startPos.x, startPos.z));

            if (distanceFromStart < minDistanceFromStart && fabs(newPos.y - startPos.y) < 3.0f) {
                tooCloseToStart = true;
            }

            bool tooCloseToOthers = false;
            float minDistance = (level == 1) ? 2.2f : 2.8f + std::min(level - 1, 3) * 0.2f;
            float minVerticalDistance = (level == 1) ? 1.5f : 2.0f + std::min(level - 1, 3) * 0.15f;

            for (const auto &existingPos : platformPositions) {
                float horizontalDistance = glm::distance(
                    glm::vec2(newPos.x, newPos.z),
                    glm::vec2(existingPos.x, existingPos.z));
                
                float verticalDistance = fabs(newPos.y - existingPos.y);

                if (horizontalDistance < minDistance && verticalDistance < 3.5f) {
                    tooCloseToOthers = true;
                    break;
                }
                
                if (horizontalDistance < 2.0f && verticalDistance < minVerticalDistance) {
                    tooCloseToOthers = true;
                    break;
                }
            }

            if (tooCloseToStart || tooCloseToOthers) {
                continue;
            }

            platformPositions.push_back(newPos);
            currentPos = newPos;
            
            if (platformsWithBananas.count(i)) {
                previousHadBanana = true;
            }
            
            i++;
        }

        // Se não conseguiu gerar todas as plataformas, avisa (restrições espaciais)
        if (platformPositions.size() < (size_t)config.platformCount) {
            std::cout << "⚠️  Aviso: Geradas " << platformPositions.size()
                      << " plataformas de " << config.platformCount
                      << " (espaço insuficiente)" << std::endl;
        }

        // Variação aleatória de cor (0.0 a 0.3 em cada canal RGB)
        std::uniform_real_distribution<float> colorVar(0.0f, 0.3f);

        // Converte posições em estruturas Platform completas com todas as propriedades
        for (size_t i = 0; i < platformPositions.size(); i++) {
            Platform platform;
            platform.pos = platformPositions[i]; // Usa a posição gerada anteriormente

            // As plataformas ficam gradualmente menores conforme o nível avança
            float sizeFactor = 1.0f - (float)i / (float)platformPositions.size() * 0.3f;
            platform.size.x = sizeDist(gen) * sizeFactor; // Largura aleatória escalada
            platform.size.y = 0.5f; // Altura fixa
            platform.size.z = sizeDist(gen) * sizeFactor; // Profundidade aleatória escalada

            // Reduz tamanho se estiver muito próxima de outra plataforma existente
            for (size_t j = 0; j < platforms.size(); j++) {
                const Platform &existing = platforms[j];
                // Calcula distância horizontal (ignora Y)
                float horizontalDist = glm::distance(
                    glm::vec2(platform.pos.x, platform.pos.z),
                    glm::vec2(existing.pos.x, existing.pos.z));

                // Se estiver muito perto (< 3m horizontal e < 2m vertical)
                if (horizontalDist < 3.0f && fabs(platform.pos.y - existing.pos.y) < 2.0f) {
                    platform.size.x = std::min(platform.size.x, 1.8f); // Limita largura
                    platform.size.z = std::min(platform.size.z, 1.8f); // Limita profundidade
                    break;
                }
            }

            // Calcula progresso no nível (0.0 = início, 1.0 = fim)
            float progress = (float)i / (float)platformPositions.size();
            glm::vec3 baseColor = config.levelColor; // Cor base do nível

            // Cor gradual: fica mais clara conforme avança + variação aleatória
            platform.color.r = baseColor.r * (0.7f + progress * 0.3f) + colorVar(gen);
            platform.color.g = baseColor.g * (0.7f + progress * 0.3f) + colorVar(gen);
            platform.color.b = baseColor.b * (0.7f + progress * 0.3f) + colorVar(gen);

            // Marca última plataforma como objetivo final
            platform.isGoalPlatform = (i == platformPositions.size() - 1);
            platform.requiresBanana = false; // Não requer banana para completar

            // Plataforma final: amarela e maior que as outras
            if (platform.isGoalPlatform) {
                platform.color = glm::vec3(1.0f, 1.0f, 0.0f); // Amarelo brilhante
                platform.size.x *= 1.5f; // 50% mais larga
                platform.size.z *= 1.5f; // 50% mais profunda
            }

            // Inicializa propriedades de movimento (padrão: estática)
            platform.isMoving = false;
            platform.moveSpeed = 0.0f;
            platform.moveDistance = 0.0f;
            platform.moveProgress = 0.0f;
            platform.moveStartPos = platform.pos;
            platform.moveDirection = glm::vec3(0.0f);
            // Inicializa propriedades de intermitência (padrão: sempre visível)
            platform.isBlinking = false;
            platform.blinkTimer = 0.0f;
            platform.blinkInterval = 2.0f; // Tempo visível
            platform.blinkIntervalInvisible = 1.0f; // Tempo invisível
            platform.isVisible = true;
            // Inicializa textura (padrão: sem textura)
            platform.textureID = 0;
            platform.hasTexture = false;
            
            // A partir do nível 2, adiciona plataformas dinâmicas (exceto a inicial e final)
            if (level >= 2 && !platform.isGoalPlatform && i > 0) {
                // Probabilidade de movimento aumenta com o nível (10% a 30%)
                float moveProbability = std::min(0.10f + (level - 2) * 0.08f, 0.30f);
                std::uniform_real_distribution<float> probDist(0.0f, 1.0f);
                
                // Níveis 4 e 5: 30% de chance de plataforma intermitente
                if ((level == 4 || level == 5) && probDist(gen) < 0.30f) {
                    platform.isBlinking = true; // Ativa modo intermitente
                    platform.blinkInterval = 4.0f + probDist(gen) * 2.0f; // 4-6s visível
                    platform.blinkIntervalInvisible = 1.0f + probDist(gen) * 0.5f; // 1-1.5s invisível
                    platform.blinkTimer = probDist(gen) * platform.blinkInterval; // Início aleatório
                    platform.color = glm::vec3(0.5f, 0.5f, 0.5f); // Cor cinzenta
                    // Aplica textura de pedra às plataformas intermitentes
                    if (rockTexID != 0) {
                        platform.textureID = rockTexID;
                        platform.hasTexture = true;
                    }
                // Se não for intermitente, pode ser móvel (baseado na probabilidade)
                } else if (probDist(gen) < moveProbability) {
                    platform.isMoving = true; // Ativa movimento
                    platform.moveSpeed = 0.6f + probDist(gen) * 0.5f; // Velocidade 0.6-1.1
                    
                    std::uniform_int_distribution<int> dirDist(0, 2);
                    int dirChoice = dirDist(gen); // Escolhe direção aleatória
                    
                    // Define direção e distância de movimento
                    if (dirChoice == 0) {
                        platform.moveDirection = glm::vec3(1.0f, 0.0f, 0.0f); // Eixo X (lateral)
                        platform.moveDistance = 1.5f + probDist(gen) * 1.5f; // 1.5-3.0 metros
                    } else if (dirChoice == 1) {
                        platform.moveDirection = glm::vec3(0.0f, 0.0f, 1.0f); // Eixo Z (frente/trás)
                        platform.moveDistance = 1.5f + probDist(gen) * 1.5f; // 1.5-3.0 metros
                    } else {
                        platform.moveDirection = glm::vec3(0.0f, 1.0f, 0.0f); // Eixo Y (vertical)
                        platform.moveDistance = 0.8f + probDist(gen) * 1.0f; // 0.8-1.8 metros
                    }
                    
                    platform.moveStartPos = platform.pos; // Guarda posição inicial
                    // Cor ligeiramente avermelhada para indicar movimento
                    platform.color = platform.color * 0.8f + glm::vec3(0.2f, 0.0f, 0.0f);
                }
            }

            // Adiciona a plataforma configurada ao vetor
            platforms.push_back(platform);
        }

        // Lambda function para gerar bananas nas plataformas selecionadas
        auto spawnBananas = [&]() {
            bananaPositions.clear(); // Limpa lista anterior
            bananaCollected.clear(); // Reset de bananas coletadas
            
            // Para cada índice de plataforma que deve ter banana
            for (int idx : platformsWithBananas) {
                if (idx < (int)platforms.size()) {
                    glm::vec3 pos = platforms[idx].pos; // Posição da plataforma
                    // Coloca banana 0.6m acima da superfície da plataforma
                    pos.y += platforms[idx].size.y / 2.0f + 0.6f;
                    bananaPositions.push_back(pos); // Adiciona posição
                    bananaCollected.push_back(false); // Marca como não coletada
                }
            }
        };

        spawnBananas(); // Executa a geração de bananas

    }
}

// Atualiza plataformas dinâmicas:
// - Plataformas intermitentes: alterna visibilidade com temporizador
// - Plataformas móveis: movimento sinusoidal
// - Move o jogador junto com a plataforma se estiver em cima
void updateMovingPlatforms(float deltaTime, Player& player) {
    // Atualiza cada plataforma do nível
    for (size_t i = 0; i < platforms.size(); i++) {
        auto& platform = platforms[i];
        
        // Atualiza plataformas intermitentes (aparecem/desaparecem)
        if (platform.isBlinking) {
            platform.blinkTimer += deltaTime; // Incrementa temporizador
            // Usa intervalo diferente dependendo se está visível ou invisível
            float currentInterval = platform.isVisible ? platform.blinkInterval : platform.blinkIntervalInvisible;
            // Quando o timer atinge o intervalo, alterna visibilidade
            if (platform.blinkTimer >= currentInterval) {
                platform.isVisible = !platform.isVisible; // Inverte estado
                platform.blinkTimer = 0.0f; // Reset do timer
            }
        }
        
        // Ignora plataformas estáticas
        if (!platform.isMoving) continue;
        
        glm::vec3 oldPos = platform.pos; // Guarda posição anterior
        
        // Incrementa progresso do movimento baseado na velocidade
        platform.moveProgress += platform.moveSpeed * deltaTime;
        
        // Calcula nova posição usando função seno (movimento suave ida-e-volta)
        platform.pos = platform.moveStartPos + platform.moveDirection * platform.moveDistance * sinf(platform.moveProgress);
        
        // Se o jogador está em cima desta plataforma, move-o junto
        if (playerOnPlatformIndex == (int)i && player.isOnGround()) {
            glm::vec3 platformMovement = platform.pos - oldPos; // Calcula deslocamento
            player.setPosition(player.getPosition() + platformMovement); // Aplica ao jogador
        }
    }
}

// Reinicia o nível atual
// Reposiciona jogador, regenera plataformas e reinicia timer
void resetLevel(Player& player) {
    // Reposiciona jogador na posição inicial (5m acima da origem)
    player.reset(glm::vec3(0.0f, 5.0f, 0.0f));
    levelCompleted = false; // Marca nível como não completado

    // Ativa vista lateral para nível 6 (modo 2D estilo plataformas clássicas)
    sideViewCamera = (currentLevel == 6);

    // Regenera o caminho de plataformas do nível atual
    generateLevelPath(currentLevel, rockGroundTexID);
    
    // Reinicia cronómetro do nível
    levelStartTime = (float)glfwGetTime();
    
    // Mostra mensagem de reset (exceto quando é mensagem de morte)
    if (!showDeathMessage) {
        displayMessage = "LEVEL RESET!";
        messageDisplayTime = (float)glfwGetTime();
    }
    showDeathMessage = false; // Reset da flag de mensagem de morte
}

// Inicia nova partida no nível selecionado do menu
// Configura estado, câmara e executa reset do nível
void startGame(Player& player) {
    // Define o nível atual baseado na opção selecionada no menu (índice + 1)
    currentLevel = levelSelectedOption + 1;
    playerDeaths = 0; // Reset do contador de mortes
    gameFinished = false; // Jogo não terminado
    gameState = PLAYING; // Muda estado de MENU para PLAYING
    
    // Ativa vista lateral para nível 6 (modo 2D)
    sideViewCamera = (currentLevel == 6);
    
    // Executa reset completo do nível (posiciona jogador, gera plataformas)
    resetLevel(player);
    // Prepara mensagem de início de nível
    char msg[64];
    snprintf(msg, sizeof(msg), "NIVEL %d START!", currentLevel);
    displayMessage = msg; // Define mensagem a mostrar no HUD
    messageDisplayTime = (float)glfwGetTime(); // Marca tempo para duração da mensagem
    std::cout << "\n🎮 Iniciando Jogo - Nível " << currentLevel << "\n" << std::endl;
}
