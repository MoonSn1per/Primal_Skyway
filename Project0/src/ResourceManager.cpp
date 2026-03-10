/**
 * @file ResourceManager.cpp
 * @brief Implementação do sistema centralizado de gestão de recursos gráficos do jogo.
 *
 * RESPONSABILIDADES:
 *  - Carregamento de modelos 3D no formato .obj usando a biblioteca Assimp
 *  - Carregamento de texturas PNG usando a biblioteca LodePNG
 *  - Sistema de cache para evitar carregar o mesmo recurso múltiplas vezes
 *  - Gestão de memória OpenGL (VAO, VBO, texturas)
 *  - Libertação automática de recursos quando já não são necessários
 *
 * PADRÃO SINGLETON:
 *  Garante que existe apenas uma instância do gestor de recursos em toda a aplicação,
 *  permitindo acesso global e centralizado aos recursos carregados.
 *
 * CACHE:
 *  Usa std::map para armazenar recursos já carregados:
 *   - modelCache: mapeia caminho do ficheiro -> ModelMesh
 *   - textureCache: mapeia caminho do ficheiro -> ID da textura OpenGL
 *
 * Todas as funções estão documentadas em formato Doxygen em português de Portugal.
 */

#include "../include/ResourceManager.h"
#include "../include/lodepng.h"
#include <GL/glew.h>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <iostream>
#include <limits>

// ============================================================================
// SINGLETON INSTANCE
// ============================================================================

/**
 * @brief Obtém a instância única do ResourceManager (padrão Singleton).
 *
 * Este método garante que existe apenas uma instância do ResourceManager
 * durante toda a execução do programa. A instância é criada na primeira
 * chamada e mantida até ao fim da aplicação.
 *
 * @return Referência para o ResourceManager global.
 *
 * @note Uso típico: ResourceManager::getInstance().loadModel("path/to/model.obj")
 */
ResourceManager& ResourceManager::getInstance() {
    static ResourceManager instance;
    return instance;
}

// ============================================================================
// CARREGAMENTO DE MODELOS 3D
// ============================================================================

// Carrega um modelo 3D do formato .obj com sistema de cache automática
// 
// FUNCIONAMENTO:
// 1. Verifica se o modelo já foi carregado anteriormente (cache)
// 2. Se sim, retorna o modelo em cache (evita carregamento duplicado)
// 3. Se não, carrega o modelo usando a biblioteca Assimp:
//    - Lê o ficheiro .obj
//    - Extrai vértices, normais e coordenadas de textura
//    - Calcula bounding box (mínimo e máximo) para colisões
//    - Procura textura associada nos materiais
//    - Cria VAO/VBO no OpenGL
//    - Carrega textura se existir
// 4. Guarda o modelo em cache
// 5. Retorna a estrutura ModelMesh com todos os dados
// 
// PARÂMETROS:
// - path: Caminho relativo para o ficheiro .obj (ex: "assets/models/monkey.obj")
// 
// RETORNA:
// - ModelMesh com VAO, número de vértices, bounding box e textura (se existir)
// - ModelMesh vazio (VAO=0) em caso de erro
/**
 * @brief Carrega um modelo 3D do formato .obj com sistema de cache automática.
 *
 * FUNCIONAMENTO:
 *  1. Verifica se o modelo já foi carregado anteriormente (cache)
 *  2. Se sim, retorna o modelo em cache (evita carregamento duplicado)
 *  3. Se não, carrega o modelo usando a biblioteca Assimp:
 *     - Lê o ficheiro .obj
 *     - Extrai vértices, normais e coordenadas de textura
 *     - Calcula bounding box (mínimo e máximo) para colisões
 *     - Procura textura associada nos materiais
 *     - Cria VAO/VBO no OpenGL
 *     - Carrega textura se existir
 *  4. Guarda o modelo em cache
 *  5. Retorna a estrutura ModelMesh com todos os dados
 *
 * @param path Caminho relativo para o ficheiro .obj (ex: "assets/models/monkey.obj")
 * @return ModelMesh com VAO, número de vértices, bounding box e textura (se existir). ModelMesh vazio (VAO=0) em caso de erro.
 */
ModelMesh ResourceManager::loadModel(const std::string& path) {
    // Verifica se o modelo já está em cache
    auto it = modelCache.find(path);
    if (it != modelCache.end()) {
        return it->second;  // Retorna modelo já carregado
    }
    
    // Carrega modelo usando Assimp
    // Flags:
    // - aiProcess_Triangulate: Converte polígonos em triângulos
    // - aiProcess_FlipUVs: Inverte coordenadas V (OpenGL vs DirectX)
    // - aiProcess_GenNormals: Gera normais se não existirem
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(path, aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_GenNormals);

    // Verifica se o carregamento foi bem-sucedido
    if(!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
        return {0, 0, glm::vec3(0.0f), glm::vec3(0.0f)};
    }

    // Array para armazenar dados dos vértices
    // Formato: [x, y, z, nx, ny, nz, u, v] por vértice
    std::vector<float> vertices;
    
    // Bounding box: guarda coordenadas mínimas e máximas do modelo
    // Usado para cálculos de colisão e escala automática
    glm::vec3 bboxMin(std::numeric_limits<float>::max());
    glm::vec3 bboxMax(std::numeric_limits<float>::lowest());

    // Procura textura difusa nos materiais do modelo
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

    // Processa todas as meshes do modelo
    // Um ficheiro .obj pode conter múltiplas meshes
    for (unsigned int m = 0; m < scene->mNumMeshes; ++m) {
        aiMesh* mesh = scene->mMeshes[m];
        
        // Itera sobre todas as faces (triângulos após triangulação)
        for (unsigned int f = 0; f < mesh->mNumFaces; ++f) {
            aiFace &face = mesh->mFaces[f];
            
            // Processa cada vértice da face
            for (unsigned int i = 0; i < face.mNumIndices; ++i) {
                unsigned int idx = face.mIndices[i];
                
                // Extrai posição do vértice (coordenadas X, Y, Z)
                glm::vec3 p(mesh->mVertices[idx].x, mesh->mVertices[idx].y, mesh->mVertices[idx].z);
                
                // Extrai coordenadas de textura (UV) se existirem
                // U = coordenada horizontal (0.0 a 1.0)
                // V = coordenada vertical (0.0 a 1.0)
                float u = 0.0f, v = 0.0f;
                if (mesh->HasTextureCoords(0)) {
                    u = mesh->mTextureCoords[0][idx].x;
                    v = mesh->mTextureCoords[0][idx].y;
                }
                
                // Adiciona posição ao array de vértices
                vertices.push_back(p.x);
                vertices.push_back(p.y);
                vertices.push_back(p.z);
                
                // Adiciona normal ao array de vértices
                // Normal: vetor perpendicular à superfície, usado para iluminação
                if (mesh->HasNormals()) {
                    glm::vec3 n(mesh->mNormals[idx].x, mesh->mNormals[idx].y, mesh->mNormals[idx].z);
                    vertices.push_back(n.x);
                    vertices.push_back(n.y);
                    vertices.push_back(n.z);
                } else {
                    // Normal padrão apontando para cima se não existir
                    vertices.push_back(0.0f);
                    vertices.push_back(1.0f);
                    vertices.push_back(0.0f);
                }
                // Adiciona coordenadas de textura ao array
                vertices.push_back(u);
                vertices.push_back(v);
                
                // Atualiza bounding box com a posição deste vértice
                // min() escolhe o menor valor em cada eixo
                // max() escolhe o maior valor em cada eixo
                bboxMin = glm::min(bboxMin, p);
                bboxMax = glm::max(bboxMax, p);
            }
        }
    }

    // Cria VAO (Vertex Array Object) e VBO (Vertex Buffer Object)
    // VAO: guarda configuração dos atributos de vértice
    // VBO: guarda os dados dos vértices na memória da GPU
    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    
    // Configura atributo 0: Posição (x, y, z)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    // Configura atributo 2: Normal (nx, ny, nz)
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(2);
    
    // Configura atributo 1: Coordenadas de textura (u, v)
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));;
    glEnableVertexAttribArray(1);

    // Calcula número total de vértices
    // Cada vértice tem 8 floats: pos(3) + normal(3) + uv(2)
    unsigned int vcount = (unsigned int)(vertices.size() / 8);

    // Variáveis para carregamento de textura
    unsigned int texID = 0;        // ID da textura OpenGL (0 = sem textura)
    bool hasTex = false;           // Flag se tem textura
    unsigned w = 0, h = 0;         // Largura e altura da textura
    std::vector<unsigned char> image;  // Buffer da imagem descodificada
    unsigned err = 1;              // Código de erro (0 = sucesso)

    // Função lambda para tentar carregar textura PNG
    // Retorna true se conseguiu carregar, false caso contrário
    auto tryLoad = [&](const std::string &texPath) {
        image.clear();  // Limpa buffer anterior
        unsigned ww = 0, hh = 0;
        unsigned e = lodepng::decode(image, ww, hh, texPath);  // Descodifica PNG
        if (e == 0 && !image.empty()) {
            w = ww; h = hh; err = 0; return true;  // Sucesso
        }
        return false;  // Falhou
    };

    // Tenta carregar textura referenciada no material do modelo
    if (!diffuseTex.empty()) {
        std::string texPath = std::string("assets/textures/") + diffuseTex;
        if (!tryLoad(texPath)) {
        }
    }

    // Se conseguiu carregar a textura, cria textura OpenGL
    if (err == 0 && !image.empty()) {
        glGenTextures(1, &texID);  // Gera ID de textura
        glBindTexture(GL_TEXTURE_2D, texID);  // Ativa textura
        
        // Envia dados da imagem para a GPU
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, image.data());
        
        // Gera mipmaps (versões reduzidas para diferentes distâncias)
        glGenerateMipmap(GL_TEXTURE_2D);
        
        // Configura modo de repetição da textura
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);  // Eixo horizontal
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);  // Eixo vertical
        
        // Configura filtros de textura para suavização
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);  // Longe
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);  // Perto
        
        hasTex = true;
        
        // Adiciona textura à cache para reutilização
        // Se outro modelo usar a mesma textura, não carrega novamente
        if (!diffuseTex.empty()) {
            std::string texPath = std::string("assets/textures/") + diffuseTex;
            textureCache[texPath] = texID;
        }
    }

    // Cria estrutura ModelMesh com todos os dados do modelo
    ModelMesh model = {VAO, vcount, bboxMin, bboxMax, texID, hasTex};
    
    // Guarda modelo em cache para futuras utilizações
    modelCache[path] = model;
    
    return model;
}

// ============================================================================
// CARREGAMENTO DE TEXTURAS
// ============================================================================

// Carrega uma textura PNG com sistema de cache automática
// 
// FUNCIONAMENTO:
// 1. Verifica se a textura já foi carregada (cache)
// 2. Se sim, retorna o ID da textura já carregada
// 3. Se não, carrega usando LodePNG:
//    - Descodifica ficheiro PNG para array de bytes RGBA
//    - Cria textura OpenGL
//    - Gera mipmaps para melhor qualidade em diferentes distâncias
//    - Configura filtros de textura
// 4. Guarda ID da textura em cache
// 5. Retorna ID da textura OpenGL
// 
// PARÂMETROS:
// - path: Caminho para ficheiro PNG (ex: "assets/textures/ground.png")
// 
// RETORNA:
// - ID da textura OpenGL (unsigned int)
// - 0 em caso de erro (ficheiro não encontrado ou inválido)
/**
 * @brief Carrega uma textura PNG com sistema de cache automática.
 *
 * FUNCIONAMENTO:
 *  1. Verifica se a textura já foi carregada (cache)
 *  2. Se sim, retorna o ID da textura já carregada
 *  3. Se não, carrega usando LodePNG:
 *     - Descodifica ficheiro PNG para array de bytes RGBA
 *     - Cria textura OpenGL
 *     - Gera mipmaps para melhor qualidade em diferentes distâncias
 *     - Configura filtros de textura
 *  4. Guarda ID da textura em cache
 *  5. Retorna ID da textura OpenGL
 *
 * @param path Caminho para ficheiro PNG (ex: "assets/textures/ground.png")
 * @return ID da textura OpenGL (unsigned int). 0 em caso de erro (ficheiro não encontrado ou inválido).
 */
unsigned int ResourceManager::loadTexture(const std::string& path) {
    // Verifica se a textura já está em cache
    auto it = textureCache.find(path);
    if (it != textureCache.end()) {
        return it->second;  // Retorna textura já carregada
    }
    
    // Descodifica ficheiro PNG para array de bytes RGBA
    std::vector<unsigned char> image;
    unsigned w = 0, h = 0;
    unsigned err = lodepng::decode(image, w, h, path);
    
    // Verifica se o carregamento foi bem-sucedido
    if (err != 0 || image.empty()) {
        return 0;  // Retorna 0 para indicar erro
    }
    
    // Cria textura OpenGL
    unsigned int texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);
    
    // Envia dados da imagem para a GPU
    // Formato: RGBA (red, green, blue, alpha) - 4 bytes por pixel
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, image.data());
    
    // Gera mipmaps (versões reduzidas) para melhor qualidade em distâncias diferentes
    glGenerateMipmap(GL_TEXTURE_2D);
    
    // Configura modo de repetição (wrap): repete a textura se UV > 1.0
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    
    // Configura filtros de textura:
    // MIN: usa trilinear filtering (suaviza quando textura está longe)
    // MAG: usa linear filtering (suaviza quando textura está perto)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    // Guarda textura em cache para futuras utilizações
    textureCache[path] = texID;
    return texID;
}

// ============================================================================
// LIMPEZA DE RECURSOS
// ============================================================================

// Liberta todos os recursos OpenGL geridos pelo ResourceManager
// 
// IMPORTANTE: Deve ser chamada antes de fechar a janela OpenGL
// 
// PROCESSO:
// 1. Apaga todos os VAOs dos modelos carregados
//    (VBOs são apagados automaticamente com o VAO)
// 2. Limpa a cache de modelos
// 3. Apaga todas as texturas da memória da GPU
// 4. Limpa a cache de texturas
// 
// NOTA: As texturas dos modelos são geridas pela textureCache,
// não pela estrutura ModelMesh, para evitar apagar a mesma textura várias vezes
/**
 * @brief Liberta todos os recursos OpenGL geridos pelo ResourceManager.
 *
 * IMPORTANTE: Deve ser chamada antes de fechar a janela OpenGL.
 *
 * PROCESSO:
 *  1. Apaga todos os VAOs dos modelos carregados (VBOs são apagados automaticamente com o VAO)
 *  2. Limpa a cache de modelos
 *  3. Apaga todas as texturas da memória da GPU
 *  4. Limpa a cache de texturas
 *
 * @note As texturas dos modelos são geridas pela textureCache, não pela estrutura ModelMesh, para evitar apagar a mesma textura várias vezes.
 */
void ResourceManager::cleanup() {
    // Limpa modelos 3D (VAO/VBO)
    for (auto& pair : modelCache) {
        glDeleteVertexArrays(1, &pair.second.VAO);
        // Não apagamos as texturas aqui - são geridas pela textureCache
        // Isto evita apagar a mesma textura várias vezes se for partilhada
    }
    modelCache.clear();  // Limpa o mapa de modelos
    
    // Limpa todas as texturas da memória da GPU
    for (auto& pair : textureCache) {
        glDeleteTextures(1, &pair.second);
    }
    textureCache.clear();  // Limpa o mapa de texturas;
}
