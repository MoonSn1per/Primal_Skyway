// Versão GLSL 3.30 (OpenGL 3.3 Core)
#version 330 core

// Entrada interpolada do vertex shader
in vec2 TexCoords;  // Coordenadas UV na textura da fonte

// Saída: cor final do fragmento (RGBA)
out vec4 color;

// Textura da fonte bitmap (caracteres ASCII 5x7)
uniform sampler2D text;
// Cor do texto (RGB)
uniform vec3 textColor;

void main()
{
    // Amostra a textura da fonte nas coordenadas UV
    vec4 sampled = texture(text, TexCoords);
    
    // Usa canal vermelho como alpha (bitmap font preto/branco)
    // Pixels brancos (r=1.0) = opaco, pixels pretos (r=0.0) = transparente
    color = vec4(textColor, sampled.r);
}
