// Guard de inclusão para evitar múltiplas definições
#ifndef RESOURCEMANAGER_H
#define RESOURCEMANAGER_H

// Biblioteca para strings C++
#include <string>
// Contêiner associativo chave-valor (hash map)
#include <map>
// Estrutura ModelMesh (VAO, texturas, bounding box)
#include "GameLogic.h"

/**
 * @class ResourceManager
 * @brief Singleton para gestão centralizada de recursos gráficos (modelos e texturas).
 *
 * Responsável por:
 *  - Carregar modelos 3D (.obj) e texturas PNG
 *  - Gerir cache para evitar carregamentos duplicados
 *  - Libertar recursos OpenGL quando já não são necessários
 *  - Garantir acesso global e único aos recursos carregados
 */
class ResourceManager {
public:
    /**
     * @brief Retorna a instância única do ResourceManager (padrão Singleton).
     * @return Referência para o ResourceManager global.
     */
    static ResourceManager& getInstance();

    /**
     * @brief Carrega modelo 3D .obj a partir de ficheiro (ou retorna do cache).
     * @param path Caminho para o ficheiro .obj.
     * @return Estrutura ModelMesh com dados do modelo carregado.
     */
    ModelMesh loadModel(const std::string& path);

    /**
     * @brief Carrega textura PNG a partir de ficheiro (ou retorna do cache).
     * @param path Caminho para o ficheiro PNG.
     * @return ID da textura OpenGL carregada.
     */
    unsigned int loadTexture(const std::string& path);

    /**
     * @brief Liberta todos os recursos em cache (VAOs, texturas OpenGL).
     * Liberta toda a memória gráfica associada aos recursos carregados.
     */
    void cleanup();

private:
    /**
     * @brief Construtor privado (Singleton não pode ser instanciado externamente).
     */
    ResourceManager() = default;

    /**
     * @brief Destrutor privado.
     */
    ~ResourceManager() = default;

    /**
     * @brief Copy constructor eliminado (impede cópias).
     */
    ResourceManager(const ResourceManager&) = delete;

    /**
     * @brief Assignment operator eliminado (impede atribuições).
     */
    ResourceManager& operator=(const ResourceManager&) = delete;

    /**
     * @brief Cache de modelos: caminho -> ModelMesh (evita recarregar .obj).
     */
    std::map<std::string, ModelMesh> modelCache;

    /**
     * @brief Cache de texturas: caminho -> ID OpenGL (evita recarregar PNG).
     */
    std::map<std::string, unsigned int> textureCache;
};

#endif
