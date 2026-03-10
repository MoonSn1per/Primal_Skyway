// Versão GLSL 3.30 (OpenGL 3.3 Core)
#version 330 core

// Atributo de entrada: posição 3D do vértice
layout(location=0) in vec3 aPos;

// Matrizes de transformação
uniform mat4 model;            // Model matrix (local -> world space)
uniform mat4 lightSpaceMatrix; // Light space matrix (world -> light clip space)

void main() {
    // Transforma vértice diretamente para clip space da luz
    // Usado para renderizar depth map (shadow map)
    gl_Position = lightSpaceMatrix * model * vec4(aPos, 1.0);
}
