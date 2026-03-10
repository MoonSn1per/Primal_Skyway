// Guard de inclusão para evitar múltiplas definições
#ifndef UIRENDERER_H
#define UIRENDERER_H

// Biblioteca de gestão de janelas e input
#include <GLFW/glfw3.h>
// Biblioteca de matemática vetorial 3D
#include <glm/glm.hpp>
// Contêiner dinâmico para vetores
#include <vector>
// Biblioteca para strings C++
#include <string>

// Declaração forward da classe Camera
class Camera;


/**
 * @struct SkinData
 * @brief Estrutura que define os dados de uma skin/modelo do jogador.
 * @var SkinData::name
 * Nome da skin (ex: "Monkey", "Baby Monkey").
 * @var SkinData::texturePath
 * Caminho para o ficheiro de textura.
 * @var SkinData::modelPath
 * Caminho para o ficheiro do modelo 3D.
 * @var SkinData::textureID
 * ID da textura OpenGL (0 se não carregada).
 */
struct SkinData {
    std::string name;          ///< Nome da skin (ex: "Monkey", "Baby Monkey")
    std::string texturePath;   ///< Caminho para ficheiro de textura
    std::string modelPath;     ///< Caminho para ficheiro do modelo 3D
    unsigned int textureID;    ///< ID da textura OpenGL (0 se não carregada)
};


/**
 * @brief Vetor com todas as skins disponíveis no jogo.
 */
extern std::vector<SkinData> availableSkins;

/**
 * @brief Índice da skin atualmente selecionada.
 */
extern int currentSkinIndex;

/**
 * @brief Largura real da janela em pixels.
 */
extern int realWidth;

/**
 * @brief Altura real da janela em pixels.
 */
extern int realHeight;

/**
 * @brief Ponteiro global para a câmara (usado em callbacks).
 */
extern Camera* g_camera;

// Funções de callback GLFW


/**
 * @brief Callback chamado quando a janela é redimensionada.
 * @param window Ponteiro para a janela GLFW.
 * @param width Nova largura da janela.
 * @param height Nova altura da janela.
 */
void framebuffer_size_callback(GLFWwindow* window, int width, int height);

/**
 * @brief Callback chamado quando o rato se move (modo primeira pessoa).
 * @param window Ponteiro para a janela GLFW.
 * @param xpos Nova posição X do rato.
 * @param ypos Nova posição Y do rato.
 */
void mouse_callback(GLFWwindow* window, double xpos, double ypos);

// Funções de renderização de menus


/**
 * @brief Renderiza o menu de seleção de skin (com preview 3D do modelo).
 * @param time Tempo atual (para animações).
 */
void renderSkinSelect(float time);

/**
 * @brief Renderiza o menu principal (Play, Instructions, Quit).
 * @param time Tempo atual (para animações).
 */
void renderMenu(float time);

/**
 * @brief Renderiza o menu de seleção de nível (lista de níveis 1-5).
 * @param time Tempo atual (para animações).
 */
void renderLevelSelect(float time);

/**
 * @brief Renderiza o ecrã de instruções (controlos e objetivos).
 */
void renderInstructions();

#endif // UIRENDERER_H
