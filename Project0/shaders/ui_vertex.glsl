// Versão GLSL 3.30 (OpenGL 3.3 Core)
#version 330 core

// Atributos de entrada do vértice
layout(location=0) in vec3 aPos;  // Posição 3D (Z normalmente 0 para UI 2D)
layout(location=1) in vec2 aTex;  // Coordenadas de textura UV

// Saída para fragment shader
out vec2 TexCoord;  // Coordenadas UV interpoladas

// Matrizes de transformação
uniform mat4 model;       // Posição/escala do elemento UI
uniform mat4 view;        // Normalmente identidade para UI
uniform mat4 projection;  // Projeção ortográfica 2D

void main(){
    // Passa coordenadas UV para fragment shader
    TexCoord = aTex;
    
    // Transforma posição para clip space (NDC)
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
