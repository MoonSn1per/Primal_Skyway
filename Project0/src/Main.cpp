/**
 * @file Main.cpp
 * @brief Ponto de entrada principal do jogo Platformer 3D
 * 
 * Este ficheiro contém a função main() e o loop principal do jogo.
 * Responsável por:
 * - Inicialização do OpenGL, GLFW e todas as bibliotecas
 * - Carregamento de recursos (modelos, texturas, shaders)
 * - Gestão do loop de jogo principal
 * - Processamento de entrada do utilizador
 * - Coordenação entre os diferentes sistemas de renderização
 * - Gestão dos estados do jogo (menu, jogo, seleção de nível)
 */

// ============================================================================
/**
 * @section INCLUSÃO DE BIBLIOTECAS
 * Bibliotecas externas e internas necessárias para o funcionamento do jogo.
 */
// ============================================================================

// Bibliotecas OpenGL e gestão de janelas
#include <GL/glew.h>              // Carregamento de extensões OpenGL
#include <GLFW/glfw3.h>            // Biblioteca para janelas e entrada
#include <glm/glm.hpp>             // Matemática (vetores, matrizes)
#include <glm/gtc/matrix_transform.hpp>  // Transformações de matrizes
#include <glm/gtc/type_ptr.hpp>    // Conversão de tipos GLM

// Bibliotecas padrão C++
#include <iostream>                // Entrada/saída consola
#include <vector>                  // Contentor dinâmico
#include <string>                  // Manipulação de texto
#include <limits>                  // Limites numéricos
#include <cmath>                   // Funções matemáticas
#include <random>                  // Geração de números aleatórios
#include <set>                     // Contentor de conjuntos
#include <fstream>                 // Leitura/escrita de ficheiros
#include <sstream>                 // Manipulação de strings

// Bibliotecas de carregamento de recursos
#include "../include/lodepng.h"    // Carregamento de imagens PNG
#include <assimp/Importer.hpp>     // Importação de modelos 3D
#include <assimp/scene.h>          // Estruturas de cena Assimp
#include <assimp/postprocess.h>    // Pós-processamento de modelos

// Headers do projeto
#include "../include/TextRenderer.h"    // Renderização de texto com FreeType
#include "../include/GameLogic.h"       // Lógica e geração de níveis
#include "../include/UIRenderer.h"      // Renderização de menus
#include "../include/Shader.h"          // Gestão de shaders GLSL
#include "../include/ResourceManager.h" // Gestão de recursos (singleton)
#include "../include/Camera.h"          // Sistema de câmara
#include "../include/Player.h"          // Física e estado do jogador
#include "../include/SceneRenderer.h"   // Renderização da cena 3D
#include "../include/ShadowRenderer.h"  // Sistema de sombras
#include "../include/HUDManager.h"      // Renderização do HUD 2D

// ============================================================================
/**
 * @section CONSTANTES GLOBAIS
 * Definição de constantes globais para configuração da janela e do jogo.
 */
// ============================================================================

// Dimensões da janela
const unsigned int SCR_WIDTH = 1280;   // Largura da janela em pixels
const unsigned int SCR_HEIGHT = 800;   // Altura da janela em pixels

// Dimensões reais do framebuffer (podem diferir em monitores HiDPI)
int realWidth = SCR_WIDTH;
int realHeight = SCR_HEIGHT;

// Resolução do mapa de sombras
const unsigned int SHADOW_WIDTH = 1024;   // Largura do depth map
const unsigned int SHADOW_HEIGHT = 1024;  // Altura do depth map

// ============================================================================
/**
 * @section VARIÁVEIS DE TEMPO E FÍSICA
 * Variáveis globais para controlo de tempo, física e gravidade.
 */
// ============================================================================

float deltaTime = 0.0f;   // Tempo desde o último frame (para movimento suave)
float lastFrame = 0.0f;   // Timestamp do frame anterior
float gravity = 25.0f;    // Aceleração da gravidade (unidades/segundo²)

// ============================================================================
/**
 * @section SISTEMAS GLOBAIS
 * Instâncias globais dos principais sistemas do jogo.
 */
// ============================================================================

TextRenderer textRenderer;                  // Renderizador de texto FreeType
std::vector<SkinData> availableSkins;       // Lista de skins disponíveis
int currentSkinIndex = 0;                   // Índice da skin atualmente selecionada


/**
 * @brief Função principal do programa
 *
 * Esta função é o ponto de entrada do jogo Platformer 3D.
 * Responsável por:
 *  - Inicializar todas as bibliotecas e sistemas necessários
 *  - Carregar recursos (modelos, texturas, shaders)
 *  - Gerir o loop principal do jogo, incluindo input, física, lógica e renderização
 *  - Gerir os diferentes estados do jogo (menu, seleção de nível, jogo, skins, instruções)
 *  - Realizar a limpeza e libertação de recursos no final
 *
 * @return 0 se execução bem-sucedida, -1 se erro de inicialização
 */
int main() {
    // ========================================================================
    // FASE 1: INICIALIZAÇÃO DE CONFIGURAÇÕES DE JOGO
    // ========================================================================
    
    /**
     * @section INICIALIZAÇÃO DE CONFIGURAÇÕES DE JOGO
     * Configura os parâmetros dos níveis do jogo.
     */
    initializeLevelConfigs();  // Configura parâmetros dos 6 níveis
    
    // ========================================================================
    // FASE 2: CONFIGURAÇÃO DO GLFW E CRIAÇÃO DA JANELA
    // ========================================================================
    
    /**
     * @section CONFIGURAÇÃO DO GLFW E CRIAÇÃO DA JANELA
     * Inicializa a biblioteca GLFW e cria a janela principal do jogo.
     */
    if (!glfwInit()) return -1;  // Inicializa GLFW, retorna erro se falhar
    
    // Configurar versão OpenGL 3.3 Core Profile
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);  // Necessário para macOS
#endif
    
    // Criar janela OpenGL
    GLFWwindow *window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Prima Sky Way", NULL, NULL);
    if (!window) {
        std::cout << "Failed to create window\n";
        return -1;
    }
    
    glfwMakeContextCurrent(window);  // Define esta janela como contexto OpenGL atual
    
    // Obter dimensões reais do framebuffer (importante para HiDPI)
    glfwGetFramebufferSize(window, &realWidth, &realHeight);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);  // Callback para redimensionamento
    
    // Configurar input do rato
    glfwSetCursorPosCallback(window, mouse_callback);           // Callback para movimento do rato
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);  // Esconder cursor (para primeira pessoa)
    
    // ========================================================================
    // FASE 3: INICIALIZAÇÃO DO GLEW
    // ========================================================================
    
    /**
     * @section INICIALIZAÇÃO DO GLEW
     * Inicializa a biblioteca GLEW para suporte a extensões OpenGL modernas.
     */
    glewExperimental = true;  // Necessário para funcionalidades modernas
    if (glewInit() != GLEW_OK) {
        std::cout << "Failed to init GLEW\n";
        return -1;
    }
    
    // ========================================================================
    // FASE 4: CONFIGURAÇÃO DO OPENGL
    // ========================================================================
    
    /**
     * @section CONFIGURAÇÃO DO OPENGL
     * Ativa funcionalidades essenciais do OpenGL como depth testing e blending.
     */
    glEnable(GL_DEPTH_TEST);  // Ativar depth testing (objetos próximos sobrepõem distantes)
    glEnable(GL_BLEND);       // Ativar blending (para transparência)
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);  // Função de blending standard
    
    // Informação de debug sobre resolução
    
    // ========================================================================
    // FASE 5: INICIALIZAÇÃO DO RENDERIZADOR DE TEXTO
    // ========================================================================
    
    /**
     * @section INICIALIZAÇÃO DO RENDERIZADOR DE TEXTO
     * Inicializa o sistema de renderização de texto (FreeType).
     */
    if (!textRenderer.initialize(realWidth, realHeight)) {
        std::cerr << "Failed to initialize text renderer" << std::endl;
    }

    // ========================================================================
    // FASE 6: COMPILAÇÃO DE SHADERS
    // ========================================================================
    
    // Shader da cena principal (iluminação Phong + sombras)
    /**
     * @section COMPILAÇÃO DE SHADERS
     * Compila e carrega os shaders necessários para a cena, sombras e UI.
     */
    Shader sceneShader("shaders/scene_vertex.glsl", "shaders/scene_fragment.glsl");
    
    // Shader para geração do mapa de profundidade (sombras)
    Shader shadowShader("shaders/shadow_vertex.glsl", "shaders/shadow_fragment.glsl");
    
    // Shader para elementos de UI (HUD, menus)
    Shader uiShader("shaders/ui_vertex.glsl", "shaders/ui_fragment.glsl");
    
    // ========================================================================
    // FASE 7: INICIALIZAÇÃO DOS RENDERIZADORES
    // ========================================================================
    
    /**
     * @section INICIALIZAÇÃO DOS RENDERIZADORES
     * Cria instâncias dos renderizadores principais: cena, sombras e HUD.
     */
    SceneRenderer sceneRenderer;    // Renderiza cena 3D (skybox, plataformas, jogador)
    ShadowRenderer shadowRenderer;  // Gera mapas de sombras
    HUDManager hudManager;          // Renderiza HUD 2D (bananas, timer, mensagens)

    // ========================================================================
    // FASE 8: CARREGAMENTO DE MODELOS 3D
    // ========================================================================
    
    // Usar ResourceManager (singleton) para evitar carregamentos duplicados
    /**
     * @section CARREGAMENTO DE MODELOS 3D
     * Carrega modelos 3D e texturas usando o ResourceManager.
     */
    ResourceManager& resMgr = ResourceManager::getInstance();
    
    // --- Carregar modelo do personagem principal (Gorila) ---
    ModelMesh playerModel = resMgr.loadModel("assets/models/gorila.obj");
    if (playerModel.VAO == 0) {
        std::cerr << "AVISO: Falha ao carregar modelo em assets/models/gorila.obj" << std::endl;
    }

    // --- Carregar modelo da banana (colecionável) ---
    bananaModel = resMgr.loadModel("assets/models/banana.obj");
    if (bananaModel.VAO == 0) {
        std::cout << "AVISO: banana.obj não encontrado" << std::endl;
    } else {
        // Se não tiver textura embutida, carregar manualmente
        if (!bananaModel.hasTexture) {
            unsigned int texID = resMgr.loadTexture("assets/textures/Banana_BaseColor.png");
            if (texID != 0) {
                bananaModel.textureID = texID;
                bananaModel.hasTexture = true;
            }
        }
    }

    // --- Carregar modelo da palmeira (decoração) ---
    palmTreeModel = resMgr.loadModel("assets/models/banana_tree.obj");
    if (palmTreeModel.VAO == 0) {
        std::cout << "AVISO: banana_tree.obj nao encontrado" << std::endl;
    } else {
        if (!palmTreeModel.hasTexture) {
            unsigned int texID = resMgr.loadTexture("assets/textures/banana_tree_txt.png");
            if (texID != 0) {
                palmTreeModel.textureID = texID;
                palmTreeModel.hasTexture = true;
            }
        }
    }

    // ========================================================================
    // FASE 9: CONFIGURAÇÃO DE SKINS DISPONÍVEIS
    // ========================================================================
    
    // Adicionar 3 skins à lista (Gorila, Macaco, Bebé Macaco)
    /**
     * @section CONFIGURAÇÃO DE SKINS DISPONÍVEIS
     * Adiciona e carrega as skins alternativas para o personagem.
     */
    availableSkins.push_back({"GORILLA", "assets/textures/Gorilla_Quad_Diffuse.png", "assets/models/gorila.obj", 0});
    availableSkins.push_back({"MONKEY", "assets/textures/monkey_txt.png", "assets/models/monkey.obj", 0});
    availableSkins.push_back({"BABY MONKEY", "assets/textures/baby_monkey_txt.png", "assets/models/baby_monkey.obj", 0});
    
    // Carregar texturas para todas as skins
    for (size_t i = 0; i < availableSkins.size(); i++) {
        unsigned int texID = resMgr.loadTexture(availableSkins[i].texturePath);
        if (texID != 0) {
            availableSkins[i].textureID = texID;
        }
    }
    
    // --- Carregar modelos adicionais para skins alternativas ---
    monkeyModel = resMgr.loadModel("assets/models/monkey.obj");
    if (monkeyModel.VAO == 0) {
        std::cout << "AVISO: monkey.obj não encontrado" << std::endl;
    }
    babyMonkeyModel = resMgr.loadModel("assets/models/baby_monkey.obj");
    if (babyMonkeyModel.VAO == 0) {
        std::cout << "AVISO: baby_monkey.obj não encontrado" << std::endl;
    }
    // Aplicar textura da primeira skin ao modelo do jogador
    if (!availableSkins.empty() && availableSkins[0].textureID != 0) {
        playerModel.textureID = availableSkins[0].textureID;
        playerModel.hasTexture = true;
    }

    // ========================================================================
    // FASE 10: INICIALIZAÇÃO DE CÂMARA E JOGADOR
    // ========================================================================
    
    // Criar instância da câmara (posição inicial atrás do jogador)
    /**
     * @section INICIALIZAÇÃO DE CÂMARA E JOGADOR
     * Cria e inicializa a câmara e o jogador.
     */
    Camera camera(glm::vec3(0.0f, 5.0f, 10.0f));
    g_camera = &camera;  // Definir ponteiro global para callback do rato
    
    // Criar e resetar jogador
    Player player;
    player.reset(glm::vec3(0.0f, 5.0f, 0.0f));

    // ========================================================================
    // FASE 11: CRIAÇÃO DE GEOMETRIA DE CUBO (PLATAFORMAS)
    // ========================================================================
    
    // Array de vértices de cubo com normais e coordenadas de textura
    // Formato: posição (3), normal (3), texCoord (2) = 8 floats por vértice
    /**
     * @section CRIAÇÃO DE GEOMETRIA DE CUBO (PLATAFORMAS)
     * Define os vértices e configura o VAO/VBO para as plataformas do jogo.
     */
    float cubeVerticesTex[] = {
        -0.5f,-0.5f,-0.5f,  0.0f,0.0f,-1.0f,  0.0f,0.0f,
         0.5f,-0.5f,-0.5f,  0.0f,0.0f,-1.0f,  1.0f,0.0f,
         0.5f, 0.5f,-0.5f,  0.0f,0.0f,-1.0f,  1.0f,1.0f,
         0.5f, 0.5f,-0.5f,  0.0f,0.0f,-1.0f,  1.0f,1.0f,
        -0.5f, 0.5f,-0.5f,  0.0f,0.0f,-1.0f,  0.0f,1.0f,
        -0.5f,-0.5f,-0.5f,  0.0f,0.0f,-1.0f,  0.0f,0.0f,
        -0.5f,-0.5f, 0.5f,  0.0f,0.0f,1.0f,   0.0f,0.0f,
         0.5f,-0.5f, 0.5f,  0.0f,0.0f,1.0f,   1.0f,0.0f,
         0.5f, 0.5f, 0.5f,  0.0f,0.0f,1.0f,   1.0f,1.0f,
         0.5f, 0.5f, 0.5f,  0.0f,0.0f,1.0f,   1.0f,1.0f,
        -0.5f, 0.5f, 0.5f,  0.0f,0.0f,1.0f,   0.0f,1.0f,
        -0.5f,-0.5f, 0.5f,  0.0f,0.0f,1.0f,   0.0f,0.0f,
        -0.5f, 0.5f, 0.5f,  -1.0f,0.0f,0.0f,  1.0f,0.0f,
        -0.5f, 0.5f,-0.5f,  -1.0f,0.0f,0.0f,  1.0f,1.0f,
        -0.5f,-0.5f,-0.5f,  -1.0f,0.0f,0.0f,  0.0f,1.0f,
        -0.5f,-0.5f,-0.5f,  -1.0f,0.0f,0.0f,  0.0f,1.0f,
        -0.5f,-0.5f, 0.5f,  -1.0f,0.0f,0.0f,  0.0f,0.0f,
        -0.5f, 0.5f, 0.5f,  -1.0f,0.0f,0.0f,  1.0f,0.0f,
         0.5f, 0.5f, 0.5f,   1.0f,0.0f,0.0f,  1.0f,0.0f,
         0.5f, 0.5f,-0.5f,   1.0f,0.0f,0.0f,  1.0f,1.0f,
         0.5f,-0.5f,-0.5f,   1.0f,0.0f,0.0f,  0.0f,1.0f,
         0.5f,-0.5f,-0.5f,   1.0f,0.0f,0.0f,  0.0f,1.0f,
         0.5f,-0.5f, 0.5f,   1.0f,0.0f,0.0f,  0.0f,0.0f,
         0.5f, 0.5f, 0.5f,   1.0f,0.0f,0.0f,  1.0f,0.0f,
        -0.5f,-0.5f,-0.5f,  0.0f,-1.0f,0.0f,  0.0f,1.0f,
         0.5f,-0.5f,-0.5f,  0.0f,-1.0f,0.0f,  1.0f,1.0f,
         0.5f,-0.5f, 0.5f,  0.0f,-1.0f,0.0f,  1.0f,0.0f,
         0.5f,-0.5f, 0.5f,  0.0f,-1.0f,0.0f,  1.0f,0.0f,
        -0.5f,-0.5f, 0.5f,  0.0f,-1.0f,0.0f,  0.0f,0.0f,
        -0.5f,-0.5f,-0.5f,  0.0f,-1.0f,0.0f,  0.0f,1.0f,
        -0.5f, 0.5f,-0.5f,  0.0f,1.0f,0.0f,   0.0f,1.0f,
         0.5f, 0.5f,-0.5f,  0.0f,1.0f,0.0f,   1.0f,1.0f,
         0.5f, 0.5f, 0.5f,  0.0f,1.0f,0.0f,   1.0f,0.0f,
         0.5f, 0.5f, 0.5f,  0.0f,1.0f,0.0f,   1.0f,0.0f,
        -0.5f, 0.5f, 0.5f,  0.0f,1.0f,0.0f,   0.0f,0.0f,
        -0.5f, 0.5f,-0.5f,  0.0f,1.0f,0.0f,   0.0f,1.0f
    };

    // Criar e configurar VAO/VBO para o cubo
    unsigned int pVAO, pVBO;
    glGenVertexArrays(1, &pVAO);
    glGenBuffers(1, &pVBO);
    glBindVertexArray(pVAO);
    glBindBuffer(GL_ARRAY_BUFFER, pVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVerticesTex), cubeVerticesTex, GL_STATIC_DRAW);
    
    // Atributo 0: Posição (3 floats)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    // Atributo 2: Normal (3 floats, offset = 3)
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(2);
    
    // Atributo 1: Coordenada de textura (2 floats, offset = 6)
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    // ========================================================================
    // FASE 12: INICIALIZAÇÃO DOS RENDERIZADORES
    // ========================================================================
    
    // Inicializar SceneRenderer com o VAO do cubo
    /**
     * @section INICIALIZAÇÃO DOS RENDERIZADORES (VAO)
     * Inicializa o SceneRenderer com o VAO do cubo e associa o shader.
     */
    sceneRenderer.initialize(pVAO);
    sceneRenderer.setShader(&sceneShader);
    
    // Carregar textura rock_ground para plataformas intermitentes
    ResourceManager& resMgr2 = ResourceManager::getInstance();
    rockGroundTexID = resMgr2.loadTexture("assets/textures/rock_ground.png");
    
    // Carregar textura de banana para o HUD
    unsigned int bananaScoreTexture = resMgr2.loadTexture("assets/textures/banana_score.png");
    bool hasBananaScoreTex = (bananaScoreTexture != 0);

    // Inicializar ShadowRenderer (cria framebuffer de profundidade)
    /**
     * @section INICIALIZAÇÃO DO SHADOWRENDERER
     * Inicializa o sistema de sombras e associa o shader de sombras.
     */
    shadowRenderer.initialize(SHADOW_WIDTH, SHADOW_HEIGHT);
    shadowRenderer.setShader(&shadowShader);

    // Inicializar HUDManager (interface 2D)
    /**
     * @section INICIALIZAÇÃO DO HUDMANAGER
     * Inicializa o HUD 2D, associa o shader de UI e o renderizador de texto.
     */
    hudManager.initialize(realWidth, realHeight);
    hudManager.setShader(&uiShader);
    hudManager.setTextRenderer(&textRenderer);

    // ========================================================================
    // LOOP PRINCIPAL DO JOGO
    // ========================================================================
    
    /**
     * @section LOOP PRINCIPAL DO JOGO
     * Loop principal responsável por processar input, atualizar lógica, física e renderizar o jogo.
     */
    while (!glfwWindowShouldClose(window)) {
        // --------------------------------------------------------------------
        // CÁLCULO DE DELTA TIME
        // --------------------------------------------------------------------
        /**
         * @subsection CÁLCULO DE DELTA TIME
         * Calcula o tempo decorrido entre frames para garantir movimento suave.
         */
        float time = (float)glfwGetTime();
        deltaTime = time - lastFrame;  // Tempo desde último frame
        lastFrame = time;
        
        // ====================================================================
        // ESTADO: MENU PRINCIPAL
        // ====================================================================
        /**
         * @subsection ESTADO: MENU PRINCIPAL
         * Processa input e renderiza o menu principal do jogo.
         */
        if (gameState == MENU) {
            // Processar input do menu
            bool upKey = glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
            bool downKey = glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
            bool enterKey = glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS;
            
            // Navegação: Cima (evitar repetição com flag)
            if (upKey && !upKeyPrev) {
                menuSelectedOption = (menuSelectedOption - 1 + MENU_OPTIONS) % MENU_OPTIONS;
            }
            // Navegação: Baixo
            if (downKey && !downKeyPrev) {
                menuSelectedOption = (menuSelectedOption + 1) % MENU_OPTIONS;
            }
            // Seleção de opção
            if (enterKey && !enterKeyPrev) {
                if (menuSelectedOption == 0) {          // Jogar
                    gameState = LEVEL_SELECT;
                    levelSelectedOption = 0;
                } else if (menuSelectedOption == 1) {   // Skins
                    gameState = SKIN_SELECT;
                    skinSelectedOption = currentSkinIndex;
                } else if (menuSelectedOption == 2) {   // Instruções
                    gameState = INSTRUCTIONS;
                } else if (menuSelectedOption == 3) {   // Sair
                    glfwSetWindowShouldClose(window, true);
                }
            }
            
            // Guardar estado anterior das teclas (debouncing)
            upKeyPrev = upKey;
            downKeyPrev = downKey;
            enterKeyPrev = enterKey;
            
            // Renderizar e apresentar menu
            renderMenu(time);
            glfwSwapBuffers(window);
            glfwPollEvents();
            continue;  // Saltar resto do loop (não processar jogo)
        }
        
        // ====================================================================
        // ESTADO: SELEÇÃO DE NÍVEL
        // ====================================================================
        /**
         * @subsection ESTADO: SELEÇÃO DE NÍVEL
         * Permite ao jogador selecionar o nível antes de jogar.
         */
        if (gameState == LEVEL_SELECT) {
            bool upKey = glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
            bool downKey = glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
            bool enterKey = glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS;
            bool escKey = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
            
            // Navegar entre níveis
            if (upKey && !upKeyPrev) {
                levelSelectedOption = (levelSelectedOption - 1 + MAX_LEVELS) % MAX_LEVELS;
            }
            if (downKey && !downKeyPrev) {
                levelSelectedOption = (levelSelectedOption + 1) % MAX_LEVELS;
            }
            // Iniciar jogo no nível selecionado
            if (enterKey && !enterKeyPrev) {
                startGame(player);  // Configura nível e estado do jogo
            }
            // Voltar ao menu
            if (escKey) {
                gameState = MENU;
            }
            
            upKeyPrev = upKey;
            downKeyPrev = downKey;
            enterKeyPrev = enterKey;
            
            renderLevelSelect(time);
            glfwSwapBuffers(window);
            glfwPollEvents();
            continue;
        }
        
        // ====================================================================
        // ESTADO: SELEÇÃO DE SKIN
        // ====================================================================
        /**
         * @subsection ESTADO: SELEÇÃO DE SKIN
         * Permite ao jogador escolher a skin do personagem.
         */
        if (gameState == SKIN_SELECT) {
            bool upKey = glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
            bool downKey = glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
            bool enterKey = glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS;
            bool escKey = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
            
            // Navegar entre skins disponíveis
            if (upKey && !upKeyPrev) {
                skinSelectedOption = (skinSelectedOption - 1 + (int)availableSkins.size()) % (int)availableSkins.size();
            }
            if (downKey && !downKeyPrev) {
                skinSelectedOption = (skinSelectedOption + 1) % (int)availableSkins.size();
            }
            // Aplicar skin selecionada
            if (enterKey && !enterKeyPrev) {
                currentSkinIndex = skinSelectedOption;
                if (currentSkinIndex < (int)availableSkins.size() && availableSkins[currentSkinIndex].textureID != 0) {
                    // Aplicar textura ao modelo correto
                    if (currentSkinIndex == 1 && monkeyModel.VAO != 0) {
                        monkeyModel.textureID = availableSkins[currentSkinIndex].textureID;
                        monkeyModel.hasTexture = true;
                    } else if (currentSkinIndex == 2 && babyMonkeyModel.VAO != 0) {
                        babyMonkeyModel.textureID = availableSkins[currentSkinIndex].textureID;
                        babyMonkeyModel.hasTexture = true;
                    } else {
                        playerModel.textureID = availableSkins[currentSkinIndex].textureID;
                        playerModel.hasTexture = true;
                    }
                }
                gameState = MENU;  // Voltar ao menu após seleção
            }
            // Cancelar e voltar ao menu
            if (escKey) {
                gameState = MENU;
            }
            
            upKeyPrev = upKey;
            downKeyPrev = downKey;
            enterKeyPrev = enterKey;
            
            renderSkinSelect(time);
            glfwSwapBuffers(window);
            glfwPollEvents();
            continue;
        }
        
        // ====================================================================
        // ESTADO: INSTRUÇÕES
        // ====================================================================
        /**
         * @subsection ESTADO: INSTRUÇÕES
         * Mostra as instruções do jogo ao utilizador.
         */
        if (gameState == INSTRUCTIONS) {
            // ESC para voltar ao menu
            if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
                gameState = MENU;
            }
            
            renderInstructions();
            glfwSwapBuffers(window);
            glfwPollEvents();
            continue;
        }
        
        // ====================================================================
        // ESTADO: A JOGAR
        // ====================================================================
        
        // Atualizar plataformas móveis
        /**
         * @subsection ESTADO: A JOGAR
         * Estado principal onde decorre o jogo (física, lógica, input, etc).
         */
        updateMovingPlatforms(deltaTime, player);

        // ESC para voltar ao menu durante o jogo
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            gameState = MENU;
            menuSelectedOption = 0;
        }

        // Tecla L: Ajustar manualmente posição da luz (debug)
        if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS) { 
            lightPos = player.getPosition() + glm::vec3(20.0f, 25.0f, 5.0f); 
        }
        
        // Tecla V: Alternar entre primeira e terceira pessoa
        bool vNow = (glfwGetKey(window, GLFW_KEY_V) == GLFW_PRESS);
        if (vNow && !vKeyPrev) {
            firstPersonMode = !firstPersonMode;
            if (firstPersonMode) {
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);  // Esconder cursor
            } else {
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);    // Mostrar cursor
            }
        }
        vKeyPrev = vNow;

        // Tecla R: Reiniciar nível atual
        if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
            displayMessage = "LEVEL RESET!";
            messageDisplayTime = glfwGetTime();
            resetLevel(player);
            levelStartTime = glfwGetTime();
        }

        // Tecla N: Avançar para próximo nível (se nível completado)
        if (glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS && levelCompleted && currentLevel < MAX_LEVELS) {
            currentLevel++;
            resetLevel(player);
            levelStartTime = glfwGetTime();
            levelCompleted = false;
            char levelMsg[64];
            snprintf(levelMsg, sizeof(levelMsg), "LEVEL %d - START!", currentLevel);
            displayMessage = levelMsg;
            messageDisplayTime = glfwGetTime();
        }

        // Tecla P: Voltar ao nível anterior (debug)
        if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS && currentLevel > 1) {
            currentLevel--;
            resetLevel(player);
            levelStartTime = glfwGetTime();
            levelCompleted = false;
            char levelMsg[64];
            snprintf(levelMsg, sizeof(levelMsg), "LEVEL %d - START!", currentLevel);
            displayMessage = levelMsg;
            messageDisplayTime = glfwGetTime();
        }

        // ====================================================================
        // FÍSICA E LÓGICA DO JOGADOR
        // ====================================================================
        /**
         * @subsection FÍSICA E LÓGICA DO JOGADOR
         * Processa movimento, saltos, física e verificação de objetivos.
         */
        if (!gameFinished && !levelCompleted) {
            // Processar movimento horizontal (WASD/Setas)
            player.processMovement(window, deltaTime, firstPersonMode, camera.getYaw(), currentLevel);
            
            // Processar saltos (Espaço)
            player.handleJump(window, spacePrev);
            
            // Atualizar física (velocidade, acelerações)
            player.update(deltaTime, gravity, currentLevel);
            
            // Processar física vertical (gravidade, colisões com plataformas)
            player.processVerticalPhysics(deltaTime, gravity, platforms, playerOnPlatformIndex);
            
            // Verificar recolha de bananas
            player.checkBananaCollection(bananaPositions, bananaCollected);
            
            // Verificar conclusão de nível (chegou à plataforma final)
            if (player.isOnGround() && playerOnPlatformIndex >= 0 && playerOnPlatformIndex < (int)platforms.size()) {
                auto &plat = platforms[playerOnPlatformIndex];
                if (plat.isGoalPlatform && !levelCompleted) {
                    levelCompleted = true;
                    levelCompletionTime = time - levelStartTime;
                    
                    displayMessage = "LEVEL COMPLETED!";
                    messageDisplayTime = time;

                    // Calcular e exibir estatísticas
                    int completionMinutes = (int)levelCompletionTime / 60;
                    int completionSeconds = (int)levelCompletionTime % 60;

                    std::cout << "\n✅ NÍVEL " << currentLevel << " COMPLETADO!" << std::endl;
                    std::cout << "⏱️  Tempo: " << completionMinutes << ":" << (completionSeconds < 10 ? "0" : "") << completionSeconds << std::endl;
                    std::cout << "☠️  Mortes: " << playerDeaths << std::endl;

                    if (currentLevel < MAX_LEVELS) {
                        std::cout << "🎮 Pressione N para o próximo nível" << std::endl;
                    } else {
                        std::cout << "\n🎉 PARABÉNS! VOCÊ COMPLETOU TODOS OS NÍVEIS!" << std::endl;
                        gameFinished = true;
                        displayMessage = "GAME COMPLETED! ALL LEVELS DONE!";
                    }
                }
            }

            // Verificar morte do jogador (caiu do mapa)
            if (player.getPosition().y < -20.0f) {
                playerDeaths++;
                displayMessage = "YOU DIED!";
                messageDisplayTime = time;
                showDeathMessage = true;
                resetLevel(player);
            }
        }

        // ====================================================================
        // RENDERIZAÇÃO - PASSE DE SOMBRAS (Shadow Pass)
        // ====================================================================
        
        // Posicionar luz à direita e acima do jogador (sombra aparece à esquerda)
        /**
         * @subsection RENDERIZAÇÃO - PASSE DE SOMBRAS (Shadow Pass)
         * Gera o mapa de sombras a partir da perspetiva da luz.
         */
        lightPos = player.getPosition() + glm::vec3(20.0f, 25.0f, 5.0f);
        
        // Calcular matriz de espaço de luz (light space matrix)
        glm::mat4 lightSpace = shadowRenderer.calculateLightSpaceMatrix(lightPos, player.getPosition());
        
        // Determinar modelo atual baseado na skin selecionada
        ModelMesh* currentModel = &playerModel;
        if (currentSkinIndex == 1 && monkeyModel.VAO != 0) {
            currentModel = &monkeyModel;
        } else if (currentSkinIndex == 2 && babyMonkeyModel.VAO != 0) {
            currentModel = &babyMonkeyModel;
        }
        
        // Renderizar mapa de profundidade (shadow map)
        shadowRenderer.renderShadowMap(player, platforms, currentModel, pVAO, currentSkinIndex, lightSpace);
        
        // ====================================================================
        // RENDERIZAÇÃO - PASSE DE CENA (Scene Pass)
        // ====================================================================
        
        // Restaurar viewport para dimensões da janela
        /**
         * @subsection RENDERIZAÇÃO - PASSE DE CENA (Scene Pass)
         * Renderiza a cena 3D principal, incluindo jogador, plataformas e ambiente.
         */
        glViewport(0, 0, realWidth, realHeight);

        // Limpar buffers de cor e profundidade
        glClearColor(0.08f, 0.1f, 0.15f, 1.0f);  // Cor de fundo azul escuro
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        // Calcular aspect ratio para projeção
        float aspectRatio = (float)realWidth / (float)realHeight;
        glm::vec3 viewPos;
        
        // --------------------------------------------------------------------
        // CONFIGURAÇÃO DA CÂMARA
        // --------------------------------------------------------------------
        
        // Calcular view matrix baseado no modo de câmara
        camera.calculateViewForGame(player.getPosition(), player.getSize(), sideViewCamera, 
                                    firstPersonMode, currentSkinIndex, currentModel);
        glm::mat4 view = camera.getViewMatrix();           // Matriz de visão
        glm::mat4 proj = camera.getProjectionMatrix(aspectRatio);  // Matriz de projeção
        viewPos = camera.getPosition();                    // Posição da câmara
        
        // --------------------------------------------------------------------
        // CONFIGURAÇÃO DE ILUMINAÇÃO
        // --------------------------------------------------------------------
        
        // Configurar uniforms de iluminação no shader da cena
        sceneRenderer.setLightingUniforms(lightPos, lightColor, viewPos, lightSpace);
        
        // Vincular mapa de sombras para leitura (texture unit 1)
        shadowRenderer.bindDepthMapForReading(1);
        
        // --------------------------------------------------------------------
        // RENDERIZAÇÃO DE ELEMENTOS 3D
        // --------------------------------------------------------------------
        
        // Renderizar skybox (fundo envolvente)
        sceneRenderer.renderSkybox(camera, player, view, proj);
        
        // Renderizar paredes de ambiente (limites do mundo)
        sceneRenderer.renderEnvironment(camera, player, view, proj);
        
        // Renderizar chão oceânico animado
        sceneRenderer.renderOceanFloor(player, view, proj);
        
        // Ativar shader da cena
        sceneShader.use();

        // Renderizar jogador com modelo e skin atual
        sceneRenderer.renderPlayer(player, currentModel, view, proj, currentSkinIndex, 
                                  currentLevel, levelCompleted, gameFinished, firstPersonMode);

        // Renderizar todas as plataformas
        sceneRenderer.renderPlatforms(platforms, view, proj, time, levelCompleted);

        // Renderizar bananas colecionáveis
        sceneRenderer.renderBananas(bananaPositions, bananaCollected, view, proj, time);
        
        // Renderizar palmeiras decorativas
        sceneRenderer.renderPalmTrees(platforms, view, proj);

        // ====================================================================
        // RENDERIZAÇÃO - HUD 2D
        // ====================================================================
        
        // Renderizar ícones de bananas no inventário
        /**
         * @subsection RENDERIZAÇÃO - HUD 2D
         * Renderiza o HUD com informações do jogador, tempo, mensagens e nível.
         */
        hudManager.renderBananaIcons(player.getBananaInventory(), bananaScoreTexture, hasBananaScoreTex);

        // Renderizar cronómetro do nível
        float currentTime = (levelCompleted) ? levelCompletionTime : (time - levelStartTime);
        hudManager.renderTimer(currentTime);
        
        // Renderizar mensagem temporária (se ativa)
        if (!displayMessage.empty() && (time - messageDisplayTime) < MESSAGE_DURATION) {
            float messageAge = time - messageDisplayTime;
            hudManager.renderMessage(displayMessage, messageAge, MESSAGE_DURATION);
        }
        
        // Renderizar informação do nível (número, estado)
        hudManager.renderLevelInfo(currentLevel, MAX_LEVELS, levelCompleted, gameFinished);

        // ====================================================================
        // FINALIZAÇÃO DO FRAME
        // ====================================================================
        
        /**
         * @subsection FINALIZAÇÃO DO FRAME
         * Troca os buffers e processa eventos de input.
         */
        glfwSwapBuffers(window);  // Trocar buffers (apresentar frame)
        glfwPollEvents();         // Processar eventos de input
    }

    // ========================================================================
    // LIMPEZA E ENCERRAMENTO
    // ========================================================================
    
    /**
     * @section LIMPEZA E ENCERRAMENTO
     * Liberta todos os recursos e termina o programa de forma segura.
     */
    std::cout << "Encerrando o jogo..." << std::endl;
    
    // Libertar todos os recursos geridos pelo ResourceManager
    ResourceManager::getInstance().cleanup();
    
    // Terminar GLFW e libertar recursos
    glfwTerminate();
    return 0;
}