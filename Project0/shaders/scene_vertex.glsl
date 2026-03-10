// Versão GLSL 3.30 (OpenGL 3.3 Core)
#version 330 core

// Atributos de entrada do vértice (vindos do VBO)
layout(location=0) in vec3 aPos;      // Posição 3D do vértice
layout(location=1) in vec2 aTex;      // Coordenadas de textura UV
layout(location=2) in vec3 aNormal;   // Normal do vértice

// Saídas para o fragment shader (interpoladas)
out vec2 TexCoord;           // Coordenadas UV interpoladas
out vec3 Normal;             // Normal transformada para world space
out vec3 FragPos;            // Posição do fragmento em world space
out vec4 FragPosLightSpace;  // Posição do fragmento no espaço da luz (para shadow mapping)

// Matrizes de transformação (uniforms constantes por draw call)
uniform mat4 model;            // Transforma de model space para world space
uniform mat4 view;             // Transforma de world space para view space (câmara)
uniform mat4 projection;       // Transforma de view space para clip space (perspectiva)
uniform mat4 lightSpaceMatrix; // Transforma para espaço da luz (ortográfica)

void main() {
    // Transforma posição do vértice para world space
    FragPos = vec3(model * vec4(aPos, 1.0));
    
    // Transforma normal para world space (usando matriz normal para preservar ortogonalidade)
    Normal = mat3(transpose(inverse(model))) * aNormal;
    
    // Passa coordenadas UV diretamente para fragment shader
    TexCoord = aTex;
    
    // Calcula posição no espaço da luz para shadow mapping
    FragPosLightSpace = lightSpaceMatrix * vec4(FragPos, 1.0);
    
    // Calcula posição final do vértice em clip space (NDC)
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
