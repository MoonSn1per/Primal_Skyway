// Versão GLSL 3.30 (OpenGL 3.3 Core)
#version 330 core

// Entrada interpolada do vertex shader
in vec2 TexCoord;  // Coordenadas UV do fragmento

// Saída: cor final do fragmento (RGBA)
out vec4 FragColor;

// Textura (sampler)
uniform sampler2D tex;  // Textura do elemento UI

// Configuração
uniform int useTex;    // 1 = usar textura, 0 = cor sólida
uniform vec3 color;    // Cor sólida RGB (se não usar textura)

void main(){
    // Amostra a textura nas coordenadas UV atuais
    vec4 t = texture(tex, TexCoord);
    
    // Se useTex ativo, usa cor da textura (com alpha)
    if (useTex == 1) FragColor = t;
    // Caso contrário, usa cor sólida (alpha = 1.0, opaco)
    else FragColor = vec4(color, 1.0);
}
