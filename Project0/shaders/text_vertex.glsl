// Versão GLSL 3.30 (OpenGL 3.3 Core)
#version 330 core

// Atributo de entrada: 4 floats (posição XY + UV)
layout (location = 0) in vec4 vertex;  // <vec2 pos, vec2 tex>

// Saída para fragment shader
out vec2 TexCoords;  // Coordenadas UV da fonte bitmap

// Projeção ortográfica 2D (pixel coordinates -> NDC)
uniform mat4 projection;

void main()
{
    // Transforma posição 2D (vertex.xy) para clip space
    // Z = 0.0 (profundidade fixa), W = 1.0 (sem perspectiva)
    gl_Position = projection * vec4(vertex.xy, 0.0, 1.0);
    
    // Passa coordenadas UV (vertex.zw) para fragment shader
    TexCoords = vertex.zw;
}
